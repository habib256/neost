#pragma once

#include "net/Socket.hpp"

#include <cstdint>
#include <vector>

class Scc;
class YM2149;

// Relie deux ports LAN émulés sur la boucle locale IPv4. Un datagramme
// transporte une trame SDLC complète, bits dans l'ordre du fil logique.
class TtLan {
public:
    TtLan(Scc& scc, const YM2149& psg) : scc_(scc), psg_(psg) {}
    ~TtLan();
    TtLan(const TtLan&) = delete;
    TtLan& operator=(const TtLan&) = delete;

    bool open(int localPort, int peerPort);
    void poll();

private:
    void send(const std::vector<uint8_t>& bits);
    bool lanSelected() const;

    Scc& scc_;
    const YM2149& psg_;
    neonet::SocketHandle socket_ = neonet::kInvalidSocket;
};
