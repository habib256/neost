#include "headless/TtLan.hpp"

#include "core/YM2149.hpp"
#include "io/Scc.hpp"

#include <array>

#ifdef _WIN32
#include <winsock2.h>
#else
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#endif

namespace {
constexpr int kHeader = 7;
constexpr unsigned kMinBits = 8 + 7; // drapeau suivi d'un abort sans drapeau final
constexpr unsigned kMaxBits = 16383 * 10 + 32; // la même borne que le SCC
constexpr size_t kMaxDatagram = kHeader + (kMaxBits + 7) / 8;

sockaddr_in endpoint(int port) {
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(static_cast<uint16_t>(port));
    return addr;
}
}

TtLan::~TtLan() {
    if (!neonet::socketValid(socket_)) return;
    scc_.setSdlcSink({});
    neonet::sockClose(socket_);
}

bool TtLan::open(int localPort, int peerPort) {
    neonet::netInitOnce();
    auto fd = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (!neonet::socketValid(fd)) return false;
    const sockaddr_in local = endpoint(localPort);
    const sockaddr_in peer = endpoint(peerPort);
#ifdef _WIN32
    u_long nonBlocking = 1;
    const bool nonblock = ioctlsocket(fd, FIONBIO, &nonBlocking) == 0;
#else
    const int flags = fcntl(fd, F_GETFL, 0);
    const bool nonblock = flags >= 0 && fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
    if (!nonblock ||
        ::bind(fd, reinterpret_cast<const sockaddr*>(&local), sizeof(local)) != 0 ||
        ::connect(fd, reinterpret_cast<const sockaddr*>(&peer), sizeof(peer)) != 0) {
        neonet::sockClose(fd);
        return false;
    }
    socket_ = fd;
    scc_.setSdlcSink([this](const std::vector<uint8_t>& bits) { send(bits); });
    return true;
}

bool TtLan::lanSelected() const {
    // [B] Atari Compendium, XBIOS « The Serial Port » : PA7 bas sélectionne
    // la prise LAN du TT, PA7 haut la prise Serial 2 du même canal SCC A.
    // [B] YM2149, §3 : en entrée (R7 D6 = 0), la résistance de rappel
    // maintient la broche haute même si le verrou de sortie R14 contient zéro.
    return (psg_.regs_[7] & 0x40) && (psg_.portALines() & 0x80) == 0;
}

void TtLan::send(const std::vector<uint8_t>& bits) {
    const auto n = bits.size();
    if (!lanSelected() || n < kMinBits || n > kMaxBits) return;
    std::vector<char> datagram(kHeader + (n + 7) / 8);
    datagram[0] = 'N'; datagram[1] = 'S'; datagram[2] = 'D'; datagram[3] = 1;
    datagram[4] = char(n >> 16); datagram[5] = char(n >> 8); datagram[6] = char(n);
    for (size_t i = 0; i < n; ++i)
        datagram[kHeader + i / 8] |= char(bits[i] << (i % 8));
    // UDP ne garantit pas la livraison si le pair arrive tard ou s'arrête.
    ::send(socket_, datagram.data(), static_cast<int>(datagram.size()), 0);
}

void TtLan::poll() {
    if (!neonet::socketValid(socket_)) return;
    std::array<char, kMaxDatagram + 1> data;
    for (unsigned packets = 0; packets < 32; ++packets) {
        const auto bytes = ::recv(socket_, data.data(), static_cast<int>(data.size()), 0);
        if (bytes < 0) return;
        if (!lanSelected()) continue;
        if (bytes < kHeader || data[0] != 'N' || data[1] != 'S' ||
            data[2] != 'D' || data[3] != 1) continue;
        const unsigned bits = (unsigned(uint8_t(data[4])) << 16) |
            (unsigned(uint8_t(data[5])) << 8) | uint8_t(data[6]);
        if (bits < kMinBits || bits > kMaxBits || static_cast<size_t>(bytes) != kHeader + (bits + 7) / 8)
            continue;
        std::vector<uint8_t> frame(bits);
        for (unsigned i = 0; i < bits; ++i)
            frame[i] = (uint8_t(data[kHeader + i / 8]) >> (i % 8)) & 1;
        scc_.receiveSdlcFrame(frame);
    }
}
