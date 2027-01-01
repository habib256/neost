// Tracer.hpp — Journalisation fine de l'exécution, pour diff avec MAME.
//
//  Branché sur le hook d'instruction du cœur : une ligne par instruction exécutée, au format de la commande `trace`
//  du débogueur MAME :
//
//      00FC0030: move.w  #$2700,SR
//
//  --regs ajoute les registres sur la même ligne (D0=… A7=… SR=…) ; --irq trace les interruptions prises (niveau et
//  vecteur), point de divergence classique entre deux émulateurs.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
#pragma once
#include <cstdint>
#include <cstdio>
#include <string>

class Cpu68k;

class Tracer {
public:
    ~Tracer() { close(); }

    // CPU actif : le désassemblage et les registres tracés sont lus via lui.
    void setCpu(const Cpu68k* c) { cpu_ = c; }

    bool open(const std::string& path);     // "" ou "-" → stdout
    bool close();          // false = trace TRONQUÉE (cf. Tracer.cpp)
    bool isOpen() const { return f_ != nullptr; }

    void setLogRegs(bool b)       { logRegs_ = b; }
    void setLogInterrupts(bool b) { logIrq_  = b; }
    // --regs030 : registres de contrôle du 68030 ajoutés EN FIN de ligne, après SR=, pour
    // que le préfixe comparable à MAME (PC, désassemblage, D0-A7, SR) reste identique.
    void setLogRegs030(bool b)    { logRegs030_ = b; }

    // Appelé pour chaque instruction exécutée en `pc`.
    void onInstruction(uint32_t pc);
    // Appelé au cycle d'acquittement d'interruption.
    void onInterrupt(int level, int vector);

    uint64_t instructionCount() const { return count_; }

private:
    const Cpu68k* cpu_ = nullptr;
    std::FILE* f_ = nullptr;
    bool ownsFile_ = false;
    bool logRegs_  = false;
    bool logIrq_   = false;
    bool logRegs030_ = false;
    uint64_t count_ = 0;
};
