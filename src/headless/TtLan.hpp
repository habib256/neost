#pragma once

#include "net/Socket.hpp"

#include <cstdint>
#include <vector>

class Scc;

// Relie deux ports LAN émulés sur la boucle locale IPv4. Un datagramme
// transporte une trame SDLC complète, bits dans l'ordre du fil logique.
class TtLan {
public:
    explicit TtLan(Scc& scc) : scc_(scc) {}
    ~TtLan();
    TtLan(const TtLan&) = delete;
    TtLan& operator=(const TtLan&) = delete;

    bool open(int localPort, int peerPort);
    void poll();

private:
    void send(const std::vector<uint8_t>& bits);

    Scc& scc_;
    neonet::SocketHandle socket_ = neonet::kInvalidSocket;
};
