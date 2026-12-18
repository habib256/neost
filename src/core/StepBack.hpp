// =============================================================================
//  StepBack.hpp — « Step Back » du débogueur : revenir d'UNE instruction.
//
//  Chaque fois que la machine quitte une pause du débogueur (pas, Step Over/Out, Run to
//  cursor, Continue, Step Frame), un ANCRAGE est pris : l'état sauvegardé de ce point
//  (Machine::saveState), avec sa date et son PC. Revenir d'une instruction :
//    1. retenir l'état présent (filet) et sa position (horloge du bus, PC) ;
//    2. recharger le dernier ancrage, rejouer instruction par instruction
//       (Machine::stepInstruction, ordonnanceur en lockstep) jusqu'à retrouver la position
//       présente : K instructions ;
//    3. contrôler que le point retrouvé est le présent : état architectural du CPU
//       (Machine::archHash) et toute la RAM. Le reste de l'état n'est pas comparé : sur le
//       bureau, la synthèse du son suit l'anneau de l'hôte, que le rejeu ne refait pas ; le
//       point d'arrivée peut donc différer de l'original dans l'état du son seulement ;
//    4. recharger l'ancrage et rejouer K-1 instructions.
//  K = 1 : l'ancrage lui-même est le point voulu, il est retiré de la pile ; on remonte
//  ensuite de pause en pause.
//
//  LIMITES (dites aussi dans l'interface et dans DEV.md) :
//    - Rien avant le premier ancrage : la première pause n'a pas de passé.
//    - Rejeu borné (kMaxReplay instructions) : au-delà, refus sans rien changer.
//    - Aucune entrée de l'hôte n'est rejouée (clavier, souris, manettes, MIDI, réseau, port
//      série vers l'hôte) : si l'une a agi entre l'ancrage et l'arrêt, ou si un périphérique
//      lit le temps réel, l'empreinte diffère, le présent est rendu et le refus le dit.
//    - Disque dur monté (GEMDOS, ACSI, SCSI, IDE, UltraSatan, clé USB) : refusé, comme le
//      retour arrière (Rewind::blocker) ; les écritures sur disquette sont rejouées à
//      l'identique, pas défaites.
//    - Pile d'ancrages bornée en octets (kBudget) : les plus anciens sont oubliés.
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

class Machine;

class StepBack {
public:
    static constexpr std::size_t kBudget = 96u << 20;          // octets d'états gardés
    static constexpr uint64_t    kMaxReplay = 4'000'000;       // instructions rejouées au plus

    // La machine va quitter une pause : ancrage de ce point. Faux si l'état ne se prend pas.
    bool anchor(Machine& m);
    // Revient d'une instruction. Faux, avec la raison en anglais (interface) ; la machine
    // est alors rendue telle qu'avant l'appel. `replayed` : instructions rejouées.
    // `settle` : ce que l'hôte fait après chacun de ses pas (le bureau jette les écritures
    // PSG et DMA horodatées, cf. AppLoop.cpp) ; appliqué au présent et au point rejoué avant
    // de comparer leurs empreintes, et au point d'arrivée.
    bool stepBack(Machine& m, std::string* why = nullptr, uint64_t* replayed = nullptr,
                  const std::function<void(Machine&)>& settle = {});
    void clear() { anchors_.clear(); bytes_ = 0; }
    std::size_t depth() const { return anchors_.size(); }

private:
    struct Anchor {
        std::vector<uint8_t> state;
        int64_t clock = 0;
        uint32_t pc = 0;
    };
    std::deque<Anchor> anchors_;
    std::size_t bytes_ = 0;
};
