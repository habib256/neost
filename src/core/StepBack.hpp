// =============================================================================
//  StepBack.hpp — « Step Back » du débogueur : revenir d'UNE instruction.
//
//  Chaque fois que la machine quitte une pause du débogueur (pas, Step Over/Out, Run to
//  cursor, Continue, Step Frame), un ANCRAGE est pris : l'état sauvegardé de ce point
//  (Machine::saveState), avec sa date et son PC, et une marque dans le journal des disques
//  durs (Machine::diskUndoMark). Ensuite, chaque entrée de l'hôte qui atteint la machine
//  (clavier, souris, manettes : Machine::setInputTap) est relevée avec l'horloge du bus.
//  Revenir d'une instruction :
//    1. retenir l'état présent (filet) et sa position (horloge du bus, PC) ;
//    2. remettre les disques durs à l'ancrage (le présent est gardé), recharger l'ancrage,
//       rejouer instruction par instruction (Machine::stepInstruction, ordonnanceur en
//       lockstep) en rendant chaque entrée relevée à son horloge, jusqu'à retrouver la
//       position présente : K instructions ;
//    3. contrôler que le point retrouvé est le présent : état architectural du CPU
//       (Machine::archHash) et toute la RAM. Le reste de l'état n'est pas comparé : sur le
//       bureau, la synthèse du son suit l'anneau de l'hôte, que le rejeu ne refait pas ; le
//       point d'arrivée peut donc différer de l'original dans l'état du son seulement.
//       Les disques reviennent au présent ;
//    4. remettre les disques à l'ancrage, recharger l'ancrage et rejouer K-1 instructions
//       (entrées comprises) ; les entrées relevées après ce point sont oubliées.
//  K = 1 : l'ancrage lui-même est le point voulu, il est retiré de la pile ; on remonte
//  ensuite de pause en pause.
//
//  Une entrée rendue l'est à la première frontière d'instruction dont l'horloge atteint la
//  sienne. Le bureau ne les pose qu'entre deux trames, frontière que le rejeu retrouve.
//
//  LIMITES (dites aussi dans l'interface et dans DEV.md) :
//    - Rien avant le premier ancrage : la première pause n'a pas de passé.
//    - Rejeu borné (kMaxReplay instructions) : au-delà, refus sans rien changer.
//    - Non rejoués : MIDI, réseau, port série vers l'hôte, et tout périphérique qui lit le
//      temps réel. Une entrée posée pendant une instruction garée (transfert du blitter à
//      cheval sur deux trames) est rendue à la fin de l'instruction. Si l'un d'eux a agi,
//      l'empreinte diffère, le présent est rendu et le refus le dit.
//    - Disques durs : un fichier GEMDOS de plus de 4 Mo, un lien, ou trop d'écritures depuis
//      l'ancrage (journaux bornés, cf. GemdosHd et io/ImageUndo) : refus qui le dit. Une image
//      montée ou changée depuis l'ancrage : refus. Les écritures sur disquette sont rejouées à
//      l'identique, pas défaites.
//    - Pile d'ancrages bornée en octets (kBudget, entrées relevées comprises) : les plus
//      anciens sont oubliés.
//  Hors état sauvegardé : les ancrages vivent le temps de la session.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <string>
#include <vector>

#include "core/Machine.hpp"

class StepBack {
public:
    static constexpr std::size_t kBudget = 96u << 20;          // octets d'états gardés
    static constexpr uint64_t    kMaxReplay = 4'000'000;       // instructions rejouées au plus

    // La machine va quitter une pause : ancrage de ce point. Faux si l'état ne se prend pas.
    // Branche aussi le relevé des entrées et le journal des disques de `m`.
    bool anchor(Machine& m);
    // Revient d'une instruction. Faux, avec la raison en anglais (interface) ; la machine
    // est alors rendue telle qu'avant l'appel. `replayed` : instructions rejouées.
    // `settle` : ce que l'hôte fait après chacun de ses pas (le bureau jette les écritures
    // PSG et DMA horodatées, cf. AppLoop.cpp) ; appliqué au présent et au point rejoué avant
    // de comparer leurs empreintes, et au point d'arrivée.
    bool stepBack(Machine& m, std::string* why = nullptr, uint64_t* replayed = nullptr,
                  const std::function<void(Machine&)>& settle = {});
    void clear() { anchors_.clear(); bytes_ = 0; }
    // Débranche le relevé et le journal des disques (débogueur fermé) ; vide la pile.
    void detach(Machine& m);
    std::size_t depth() const { return anchors_.size(); }
    // Entrées relevées depuis le dernier ancrage (tests, diagnostic).
    std::size_t inputsSinceLastPause() const { return anchors_.empty() ? 0 : anchors_.back().inputs.size(); }

private:
    struct Input {
        int64_t clock = 0;
        Machine::HostInput in;
    };
    struct Anchor {
        std::vector<uint8_t> state;
        int64_t clock = 0;
        uint32_t pc = 0;
        std::vector<Input> inputs;           // relevées depuis cet ancrage, dans l'ordre
        Machine::DiskMark disk;
        // Entrées que l'état sauvegardé ne porte pas (adaptateur parallèle, boutons des pads
        // du STE) : le frontend les repose à chaque trame, le rejeu les rend telles qu'alors.
        uint8_t parJoy[2] = {0, 0};
        bool parAttached = false;
        uint32_t padButtons[2] = {0, 0};
    };
    void record(Machine& m, const Machine::HostInput& in);
    bool loadAnchor(Machine& m, const Anchor& a, std::string* error);
    // Rend les entrées de `a` d'horloge ≤ `upTo` à partir de l'indice `next`.
    void feed(Machine& m, const Anchor& a, std::size_t& next, int64_t upTo);
    std::size_t anchorBytes(const Anchor& a) const { return a.state.size() + a.inputs.size() * sizeof(Input); }

    std::deque<Anchor> anchors_;
    std::size_t bytes_ = 0;
    bool replaying_ = false;
};
