// =============================================================================
//  HeatSession.hpp — Carte de chaleur, lot 3 : QUAND l'enregistreur est branché.
//
//  La fenêtre « Memory Heatmap » du débogueur ne paie l'enregistrement (≈ ×1,7 sur
//  le temps d'émulation, cf. core/HeatMap.hpp) que tant qu'on la REGARDE. Cette
//  classe tient la règle, une fois par trame du GUI, sans rien savoir d'ImGui :
//
//    Shown  — fenêtre réellement dessinée : carte allouée et attachée à la machine.
//    Hidden — repliée, onglet caché, mode borne, plein écran : DÉTACHÉE mais
//             gardée, puis EFFACÉE au réaffichage — une carte trouée (des trames
//             sans enregistrement) ne doit pas passer pour vivante.
//    Closed — fenêtre fermée : détachée ET libérée.
//
//  Couche détail (comptes, PC, source du maître) : demandée par l'appelant (mode
//  Cumulative, inspecteur), allouée paresseusement par HeatMap.
//
//  ⚠ Contrat de durée de vie : la session détache sa machine à sa destruction et à
//  release() ; une Machine ne doit donc pas mourir avant la session qui l'écoute
//  sans être passée par release(). Le GUI le garantit par l'ordre des membres de
//  App (la fenêtre, déclarée après `machine`, est détruite avant elle). Changer de
//  machine (pointeur différent) détache l'ancienne — encore vivante par ce contrat.
//
//  Aucune dépendance GUI. (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include "core/HeatMap.hpp"
#include "core/Machine.hpp"
#include <cstdint>
#include <memory>

namespace neost::heatview {

enum class Presence : uint8_t { Closed, Hidden, Shown };

class Session {
public:
    Session() = default;
    ~Session() { release(); }
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    // Une fois par trame du GUI, avec l'état RÉEL de la fenêtre.
    void frame(Machine& m, Presence p, bool detail) {
        switch (p) {
            case Presence::Closed:
                release();
                return;
            case Presence::Hidden:
                detach();
                if (map_) stale_ = true;
                return;
            case Presence::Shown:
                if (machine_ && machine_ != &m) detach();
                if (!map_) { map_ = std::make_unique<HeatMap>(); stale_ = false; }
                if (stale_) { map_->clear(); stale_ = false; }
                if (map_->detail() != detail) map_->setDetail(detail);
                if (!machine_) {
                    m.attachHeatMap(map_.get());
                    machine_ = &m;
                    ++attaches_;
                }
                return;
        }
    }
    // Détache et libère (fermeture, arrêt du GUI).
    void release() {
        detach();
        map_.reset();
        stale_ = false;
    }
    HeatMap* map() const { return map_.get(); }
    bool attached() const { return machine_ != nullptr; }
    unsigned attaches() const { return attaches_; }   // instrumentation (tests)

private:
    void detach() {
        if (!machine_) return;
        machine_->attachHeatMap(nullptr);   // valide d'abord l'instruction en attente
        machine_ = nullptr;
    }
    std::unique_ptr<HeatMap> map_;
    Machine* machine_ = nullptr;
    bool stale_ = false;
    unsigned attaches_ = 0;
};

}  // namespace neost::heatview
