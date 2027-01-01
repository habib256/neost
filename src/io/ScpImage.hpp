// ScpImage.hpp — images SCP (SuperCard Pro) → modèle STX.
//
// Une image SCP garde les intervalles entre transitions magnétiques, lus sur un ou plusieurs tours. Le séparateur de
// données du WD1772 en tire des cellules MFM, puis ipf::toStx y lit secteurs, CRC et durées, comme pour CT Raw.
//
// (c) 2026 VERHILLE Arnaud — projet NeoST (GPL 3).
#pragma once
#include "io/IpfImage.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace scp {

// Un tour de tout le disque : conteneur STX et durées des pistes, comme ipf::toStx les rend.
struct Turn {
    std::vector<uint8_t> stx;
    std::vector<ipf::TrackRev> revs;
};

bool hasHeader(const uint8_t* p, std::size_t n);

// Décode piste par piste : une image de 40 Mo ne déploie jamais toutes ses cellules à la fois. `stats` porte sur le
// premier tour. `warning` reçoit une anomalie qui n'empêche pas la lecture.
bool toTurns(const std::vector<uint8_t>& raw, std::vector<Turn>& out, ipf::StxStats* stats = nullptr,
             std::string* err = nullptr, std::string* warning = nullptr);

// Identité compacte du fichier, gardée à la place de ses dizaines de mégaoctets.
std::vector<uint8_t> fingerprint(const std::vector<uint8_t>& raw);

}  // namespace scp
