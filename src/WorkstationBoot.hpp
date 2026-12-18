#pragma once
// =============================================================================
//  Démarrage et arrêt d'une NeoST Workstation, vus de l'hôte.
//
//  WorkstationBoot suit le démarrage (EmuTOS → FreeMiNT → XaAES → bureau) par des
//  événements de la machine, sans rien y changer : appels du pilote fVDI (NatFeats)
//  et commandes reçues par le disque IDE. Le bureau rythme la machine d'après lui
//  (démarrage accéléré, bandeau de progression) ; l'émulation reste celle d'un
//  démarrage à 100 %, trame pour trame.
//
//  Événements retenus, relevés sur le profil Ocean (EmuTOS 1.4 US, fVDI 57454496,
//  FreeMiNT 816d5f70), headless, 2026-12-18 [D] observé sous NeoST @ 273c7d571 :
//    · trame ~500 : premier appel du pilote (FVDI.PRG du dossier AUTO, juste avant le
//      noyau MINT-816.PRG) ;
//    · trame ~900 : OpenWk, XaAES ouvre la station physique en haute résolution ;
//    · trame ~1300 : premiers TextArea (barre de menus de XaAES), puis TeraDesk dessine
//      le fond jusqu'à la trame ~1690 ;
//    · ensuite plus aucun appel ni aucune commande disque. Entre OpenWk et le bureau,
//      le plus long silence commun aux deux mesurait 29 trames (0,5 s).
//  Prêt = OpenWk vu, puis kQuietSeconds de silence complet (4 fois ce plus long trou) ;
//  garde : kGuardSeconds de temps émulé. Les appels Mouse ne comptent pas : ils suivent
//  la souris de l'utilisateur.
//
//  WorkstationShutdown demande l'arrêt à XaAES comme le ferait l'utilisateur :
//  Ctrl+Alt+H, puis O dans l'alerte « Halt System ». [C] FreeMiNT 816d5f70 :
//  xaaes/src.km/k_keybd.c:835-856 (Ctrl+Alt+H → ce_dispatch_shutdown(HALT_SYSTEM)),
//  k_main.c:1405-1440 (alerte, bouton 2 = OK), init.c:733-734 (s_hutdown(SHUT_POWER)
//  après la fin des applications), sys/dos.c:656-780 (SIGTERM, synchronisation,
//  démontage), sys/arch/halt.c:80-83 (hw_poweroff → NF_SHUTDOWN, que NeoST reçoit
//  comme nf.exiting). Le bouton par défaut de l'alerte est Cancel (def = 1) : Entrée
//  annule ; la lettre soulignée O choisit OK [D] observé sous NeoST @ 273c7d571.
//  L'arrêt démonte C: : FreeMiNT y repose le bit « propre » de la FAT
//  ([C] sys/fatfs.c:5672-5676 et 7830-7834).
//
//  Aucun état sauvegardé, aucune variable d'environnement : partagé par les frontends.
//  Les fonctions prennent la machine en paramètre de modèle (Machine, avec nf et ide) :
//  l'en-tête reste léger pour gui/App.hpp, qui n'inclut pas core/Machine.hpp.
// =============================================================================
#include "core/NfVdi.hpp"
#include "core/Pacing.hpp"

#include <cstdint>

namespace neost {

class WorkstationBoot {
public:
    enum class Stage : uint8_t { Off, EmuTos, FreeMint, Xaaes, Desktop, Ready, GaveUp };
    static constexpr double kQuietSeconds = 2.0;
    static constexpr double kGuardSeconds = 150.0;

    // Mise sous tension ou reset d'une Workstation : le suivi repart d'EmuTOS.
    template <class M> void start(const M& m) {
        stage_ = Stage::EmuTos;
        seconds_ = quiet_ = 0.0;
        frames_ = 0;
        remember(m);
    }
    void stop() { stage_ = Stage::Off; }

    // Après chaque trame émulée. Vrai si l'étape a changé.
    template <class M> bool onFrame(const M& m) {
        if (!booting()) return false;
        const NfVdiActivity a = m.nf.vdiActivity();
        const uint64_t ide = m.ide.commandCount();
        // Un pilote recréé (reconfiguration) repart de zéro : la différence est alors la valeur.
        auto delta = [](uint64_t now, uint64_t before) { return now >= before ? now - before : now; };
        const uint64_t calls = delta(a.calls - a.mouse, last_.calls - last_.mouse);
        const uint64_t opens = delta(a.opens, last_.opens), texts = delta(a.texts, last_.texts);
        const uint64_t disk = delta(ide, lastIde_);
        last_ = a;
        lastIde_ = ide;
        const double frame = pacing::frameMillis(m.frameCycles()) / 1000.0;
        seconds_ += frame;
        ++frames_;
        const Stage before = stage_;
        if (stage_ == Stage::EmuTos && calls) stage_ = Stage::FreeMint;
        if (opens && stage_ < Stage::Xaaes) stage_ = Stage::Xaaes;
        if (texts && stage_ == Stage::Xaaes) stage_ = Stage::Desktop;
        if (stage_ >= Stage::Xaaes) {
            quiet_ = calls || disk ? 0.0 : quiet_ + frame;
            if (quiet_ >= kQuietSeconds) stage_ = Stage::Ready;
        }
        if (booting() && seconds_ >= kGuardSeconds) stage_ = Stage::GaveUp;
        return stage_ != before;
    }

    Stage stage() const { return stage_; }
    bool booting() const { return stage_ >= Stage::EmuTos && stage_ <= Stage::Desktop; }
    double seconds() const { return seconds_; }      // temps émulé depuis start
    long frames() const { return frames_; }
    // Étape lisible, en anglais (interface et journal).
    static const char* label(Stage s) {
        switch (s) {
        case Stage::EmuTos: return "EmuTOS";
        case Stage::FreeMint: return "FreeMiNT";
        case Stage::Xaaes: return "XaAES";
        case Stage::Desktop: return "desktop";
        case Stage::Ready: return "ready";
        case Stage::GaveUp: return "no desktop seen";
        default: return "off";
        }
    }
    // Rang de l'étape en cours de démarrage (1 à 4), 0 hors démarrage.
    int step() const { return booting() ? int(stage_) : 0; }
    static constexpr int kSteps = 4;

private:
    template <class M> void remember(const M& m) {
        last_ = m.nf.vdiActivity();
        lastIde_ = m.ide.commandCount();
    }
    Stage stage_ = Stage::Off;
    double seconds_ = 0.0, quiet_ = 0.0;
    long frames_ = 0;
    NfVdiActivity last_;
    uint64_t lastIde_ = 0;
};

// Arrêt propre demandé à XaAES. Appeler beforeFrame avant chaque trame émulée et afterFrame
// après ; l'invité a fini quand la machine signale nf.exiting (NF_SHUTDOWN).
class WorkstationShutdown {
public:
    enum class Phase : uint8_t { Idle, Keys, Alert, Confirm, Waiting, NoAlert, NoAnswer };
    static constexpr double kAlertSeconds = 5.0;     // l'alerte de XaAES doit paraître avant
    static constexpr double kAnswerSeconds = 30.0;   // puis l'invité s'éteindre avant
    static constexpr double kSettleSeconds = 0.25;   // alerte dessinée : calme avant la touche O

    void start() { phase_ = Phase::Keys; frame_ = 0; seconds_ = quiet_ = 0.0; drawn_ = false; first_ = true; }
    void cancel() { phase_ = Phase::Idle; }
    Phase phase() const { return phase_; }
    bool active() const { return phase_ == Phase::Keys || phase_ == Phase::Alert || phase_ == Phase::Confirm
                                  || phase_ == Phase::Waiting; }
    bool stuck() const { return phase_ == Phase::NoAlert || phase_ == Phase::NoAnswer; }
    double seconds() const { return seconds_; }
    // Attendre encore : la garde repart (une application invitée attend une réponse).
    void keepWaiting() { if (stuck()) { phase_ = Phase::Waiting; seconds_ = 0.0; } }

    template <class M> void beforeFrame(M& m) {
        // Ctrl, Alt, H tenus ensemble puis relâchés, une trame d'écart (scancodes IKBD).
        static constexpr struct { int at; uint8_t code; bool down; } kChord[] = {
            {0, 0x1D, true}, {1, 0x38, true}, {2, 0x23, true}, {4, 0x23, false}, {5, 0x38, false}, {6, 0x1D, false}};
        if (phase_ == Phase::Keys) {
            for (const auto& k : kChord) if (k.at == frame_) m.keyEvent(k.code, k.down);
            if (frame_ == 6) { phase_ = Phase::Alert; seconds_ = 0.0; }
        } else if (phase_ == Phase::Confirm) {
            if (frame_ == 0) m.keyEvent(0x18, true);          // O : bouton OK de l'alerte
            if (frame_ == 3) { m.keyEvent(0x18, false); phase_ = Phase::Waiting; seconds_ = 0.0; }
        }
        ++frame_;
    }
    template <class M> void afterFrame(const M& m) {
        if (!active()) return;
        const NfVdiActivity a = m.nf.vdiActivity();
        const uint64_t drawn = a.calls - a.mouse;
        const double frame = pacing::frameMillis(m.frameCycles()) / 1000.0;
        seconds_ += frame;
        if (phase_ == Phase::Keys || phase_ == Phase::Alert) {
            // L'alerte se dessine (appels fVDI), puis l'écran se calme : elle attend sa réponse.
            if (!first_ && drawn != drawnBefore_) { drawn_ = true; quiet_ = 0.0; }
            else if (drawn_) quiet_ += frame;
        }
        if (phase_ == Phase::Alert) {
            if (drawn_ && quiet_ >= kSettleSeconds) { phase_ = Phase::Confirm; frame_ = 0; }
            else if (seconds_ >= kAlertSeconds) phase_ = Phase::NoAlert;
        } else if (phase_ == Phase::Waiting && seconds_ >= kAnswerSeconds) {
            phase_ = Phase::NoAnswer;
        }
        first_ = false;
        drawnBefore_ = drawn;
    }

private:
    Phase phase_ = Phase::Idle;
    int frame_ = 0;
    double seconds_ = 0.0, quiet_ = 0.0;
    bool drawn_ = false, first_ = true;
    uint64_t drawnBefore_ = 0;
};

} // namespace neost
