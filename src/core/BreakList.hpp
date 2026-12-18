// =============================================================================
//  BreakList.hpp — LA liste des points d'arrêt du débogueur : exécution, lecture,
//  écriture, lecture+écriture, et l'ancienne garde d'un octet (tout accès).
//
//  Le moteur reste celui de Cpu68k (points d'arrêt du PC, gardes d'un octet, plages
//  typées WatchRanges, condition sur registre pour l'exécution) ; la liste y ajoute ce
//  que le moteur ne sait pas :
//    · désactiver sans effacer : une entrée désactivée est retirée du moteur et gardée
//      ici avec sa condition, réarmée telle quelle ;
//    · compter les passages et « laisser passer N fois » : à chaque arrêt du moteur,
//      `onStop` retrouve l'entrée, compte, et dit s'il faut repartir aussitôt ;
//    · une condition sur registre pour les lectures et écritures aussi (celle de
//      l'exécution reste évaluée par Cpu68k, avant l'arrêt) ;
//    · la raison de l'arrêt, en clair, pour le bandeau du débogueur.
//  `reconcile` reprend ce que d'autres ont posé ou retiré directement dans Cpu68k
//  (marge du listing, carte de chaleur, ligne de commande) : la liste ne ment jamais
//  sur ce qui est armé.
//
//  Ni dans neost.cfg ni dans l'état de la machine. Testée par neost-selftest
//  (tests/breaklist_logic.cpp) sur un 68000 réel.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

class Cpu68k;

namespace neost::breaklist {

enum class Kind : uint8_t { Exec, Read, Write, ReadWrite, Access };
const char* kindName(Kind k);   // « execute », « read », « write », « read/write », « any access »

struct Condition {
    bool     on = false;
    unsigned reg = 0;            // D0-D7 (0-7), A0-A7 (8-15)
    uint8_t  op = 0;             // Cpu68k::BreakCompare
    uint32_t value = 0;          // non signé
};
bool evalCondition(const Condition& c, uint32_t regValue);

struct Entry {
    Kind     kind = Kind::Exec;
    uint32_t lo = 0, hi = 0;     // bornes incluses (exécution et accès : lo == hi)
    bool     enabled = true;
    uint64_t hits = 0;           // arrêts comptés (condition vraie)
    uint32_t pass = 0;           // laisser passer les N premiers
    Condition cond;
};

struct Stop {
    bool        known = false;   // l'arrêt vient d'une entrée de la liste
    bool        resume = false;  // la laisser passer : repartir sans s'arrêter
    int         index = -1;
    std::string reason;          // texte du bandeau (anglais, interface)
};

class List {
public:
    const std::vector<Entry>& entries() const { return entries_; }
    int  find(Kind k, uint32_t lo, uint32_t hi) const;
    // Ajoute (ou réactive l'entrée identique) et l'arme. Faux : refusée par le moteur
    // (plage qui reboucle sur l'espace d'adresses).
    bool add(Cpu68k& cpu, Kind k, uint32_t lo, uint32_t hi);
    void remove(Cpu68k& cpu, int index);
    void clear(Cpu68k& cpu);
    void setEnabled(Cpu68k& cpu, int index, bool on);
    void setPass(int index, uint32_t n);
    void resetHits(int index);
    void setCondition(Cpu68k& cpu, int index, const Condition& c);
    // Exécution : pose ou retire, comme un clic dans la marge.
    void toggleExec(Cpu68k& cpu, uint32_t addr);

    // Reprend l'état du moteur (entrées posées ou retirées ailleurs).
    void reconcile(Cpu68k& cpu);
    // Le moteur vient de s'arrêter (Cpu68k::breakpointHit) : quelle entrée, faut-il repartir ?
    Stop onStop(Cpu68k& cpu, int addressDigits);

    const std::string& lastReason() const { return lastReason_; }
    int lastIndex() const { return lastIndex_; }
    void forgetStop() { lastReason_.clear(); lastIndex_ = -1; }

private:
    void arm(Cpu68k& cpu, const Entry& e) const;
    void disarm(Cpu68k& cpu, const Entry& e) const;
    std::vector<Entry> entries_;
    std::string lastReason_;
    int lastIndex_ = -1;
};

}  // namespace neost::breaklist
