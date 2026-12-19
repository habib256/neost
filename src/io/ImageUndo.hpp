// =============================================================================
//  ImageUndo.hpp — Journal d'annulation des écritures dans une image disque hôte.
//
//  POURQUOI. Le « Step Back » du débogueur (core/StepBack) recharge un état pris à la
//  dernière pause et rejoue jusqu'au présent. Le contenu d'une image de disque dur (ACSI,
//  SCSI, IDE, UltraSatan, clé USB) vit dans le fichier hôte, hors de l'état : sans journal,
//  le rejeu relisait des secteurs déjà réécrits par l'avenir qu'il refait.
//
//  COMMENT. Un INTERVALLE par point de reprise (mark, identifiant fourni par l'appelant) :
//  avant la première écriture d'un bloc de 512 octets dans l'intervalle courant, son contenu
//  d'avant est lu et gardé. rollback(id) réécrit dans le fichier le contenu de chaque bloc
//  touché depuis `id`, tel qu'il était à ce point ; avec `keep`, le présent est d'abord lu,
//  et restore(keep) le rend (rejeu de contrôle, refus). Écriture en place : un FILE* ouvert
//  reste valable.
//
//  LIMITES. Borné (kMaxBytes de blocs gardés) : au-delà, les intervalles les plus anciens sont
//  oubliés, et un intervalle trop gros à lui seul devient irréversible (`broken`). Un bloc
//  court (fin d'image non multiple de 512) rend l'intervalle irréversible. Hors état
//  sauvegardé, sans effet sur l'émulation : éteint, touch() ne fait rien.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <map>
#include <vector>

class ImageUndo {
public:
    static constexpr std::size_t kBlock = 512;
    static constexpr std::size_t kMaxBytes = 64u << 20;     // blocs gardés, par image
    static constexpr std::size_t kMaxIntervals = 1u << 16;

    struct Interval {
        uint64_t id = 0;
        bool broken = false;
        std::size_t bytes = 0;
        std::map<uint64_t, std::vector<uint8_t>> before;    // bloc → contenu d'avant
    };
    // De quoi rendre le présent après un rollback (cf. restore).
    struct Keep {
        bool used = false;
        std::deque<Interval> intervals;
        std::size_t bytes = 0;
        std::map<uint64_t, std::vector<uint8_t>> present;
    };

    void setOn(bool on) { if (on != on_) clear(); on_ = on; }
    bool on() const { return on_; }
    void clear() { intervals_.clear(); bytes_ = 0; }
    // Ouvre l'intervalle `id` : ce qui sera écrit ensuite pourra être défait jusqu'ici.
    void mark(uint64_t id);
    // Avant d'écrire [offset, offset+len) dans `fp`. Change la position du fichier : à appeler
    // AVANT le fseek de l'écriture.
    void touch(FILE* fp, uint64_t offset, uint64_t len);
    // Le point `id` est-il connu, et tout ce qui le suit réversible ?
    bool can(uint64_t id) const;
    // Remet dans `fp` le contenu de chaque bloc touché depuis `id` tel qu'il était à ce point.
    // L'intervalle `id` reste, vide, pour la suite ; les suivants sont oubliés. `keep` non
    // nul : le présent et le journal sont d'abord gardés (restore). Faux si can(id) est faux,
    // ou si l'hôte refuse une lecture ; rien n'est alors changé.
    bool rollback(FILE* fp, uint64_t id, Keep* keep);
    // Rend le présent gardé par rollback, y compris pour les blocs écrits depuis le rollback.
    void restore(FILE* fp, Keep& keep);

    std::size_t bytes() const { return bytes_; }
    std::size_t intervals() const { return intervals_.size(); }

private:
    void trim();
    static bool readBlock(FILE* fp, uint64_t block, std::vector<uint8_t>& out);
    static bool writeBlock(FILE* fp, uint64_t block, const std::vector<uint8_t>& data);

    bool on_ = false;
    std::deque<Interval> intervals_;
    std::size_t bytes_ = 0;
};
