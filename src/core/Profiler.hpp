// =============================================================================
//  Profiler.hpp — profileur du débogueur : temps et exécutions par adresse.
//
//  Branché sur le 68000/68030 (Cpu68k::setProfiler) au même point que le Tracer et la
//  carte de chaleur : l'annonce de chaque instruction (willExecute). L'instruction N est
//  datée à son annonce ; à l'annonce de N+1, la différence d'horloge DU CŒUR (cycles du
//  CPU : 8, 16 ou 32 MHz selon la machine) lui est attribuée. Ce qui se passe entre deux
//  annonces lui revient donc : attentes du bus, prise d'une interruption, temps passé en
//  STOP. Une instruction qui part en erreur de bus ou d'adresse est comptée aussi.
//
//  ⚠ OBSERVATION. Rien n'est sérialisé, rien n'est lu sur le bus, l'horloge est lue sans
//  être avancée : attaché ou non, la machine suit la même trajectoire (neost-selftest le
//  vérifie sur ST, STE, TT et Falcon). Détaché, il ne coûte qu'un test de pointeur, partagé
//  avec le Tracer et la carte de chaleur (CpuState::execHooks).
//
//  La carte de chaleur compte déjà les exécutions par cellule de mémoire physique, mais
//  ni les cycles ni l'adresse logique de l'instruction : d'où ce compteur à part.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

class SymbolTable;

class Profiler {
public:
    struct Entry { uint64_t count = 0, cycles = 0; };

    // Annonce d'une instruction à `pc`, horloge du cœur `clock`.
    void onInstruction(uint32_t pc, int64_t clock) {
        if (pending_) attribute(clock);
        pending_ = true;
        pc_ = pc;
        start_ = clock;
    }
    // Fin d'un intervalle (Stop, arrêt du débogueur) : l'instruction en attente reçoit
    // ses cycles jusqu'à `clock` et n'est plus en attente.
    void flush(int64_t clock) { if (pending_) attribute(clock); pending_ = false; }
    // Abandonne l'instruction en attente sans la compter (chargement d'état, reset).
    void forgetPending() { pending_ = false; }
    void clear() { map_.clear(); pending_ = false; instructions_ = cycles_ = 0; }

    const std::unordered_map<uint32_t, Entry>& entries() const { return map_; }
    uint64_t instructions() const { return instructions_; }
    uint64_t cycles() const { return cycles_; }

    // Ligne de tableau : par adresse, ou par routine (symbole, sinon bloc de 256 octets).
    struct Row {
        uint32_t addr = 0;          // adresse (par adresse) ou début de la routine / du bloc
        std::string name;           // « symbole » ou « $E12D00-$E12DFF » ; vide par adresse
        uint64_t count = 0, cycles = 0;
        uint32_t lines = 1;         // adresses distinctes regroupées
    };
    enum class Sort { Cycles, Count, Address };
    std::vector<Row> byAddress(Sort sort) const;
    std::vector<Row> byRoutine(const SymbolTable& symbols, Sort sort) const;

private:
    void attribute(int64_t clock) {
        Entry& e = map_[pc_];
        ++e.count;
        const uint64_t d = clock > start_ ? uint64_t(clock - start_) : 0;
        e.cycles += d;
        ++instructions_;
        cycles_ += d;
    }
    std::unordered_map<uint32_t, Entry> map_;
    bool     pending_ = false;
    uint32_t pc_ = 0;
    int64_t  start_ = 0;
    uint64_t instructions_ = 0, cycles_ = 0;
};
