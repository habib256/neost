#pragma once
#include "io/Rtc.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <string_view>

class StateArchive;

// Dallas DS1287 du Falcon. Les deux ports sur la voie basse du bus
// sélectionnent l'un des 64 octets puis accèdent à son contenu.
// [B] Dallas DS12887 rév. 022798 (description complète du DS1287, à laquelle sa
// fiche d'une page « 031794 » renvoie) : registres A-D p. 8-10, alarmes p. 6.
// [B] Schéma Falcon030 rév. A, feuille 2 (U64, lu sur image) : AD0-7 sur DATA0-7 ;
// broches IRQ (19), SQW (23) et CKO (21) sans fil ; RESET (18) sur le circuit RC
// de mise sous tension. Les drapeaux PF/AF/UF ne servent donc qu'à la scrutation du
// registre C : ils sont calculés à la demande, au rattrapage du calendrier, sans
// événement d'ordonnanceur.
class FalconNvram {
public:
    FalconNvram();
    // Broche RESET : mise sous tension seulement (cf. ci-dessus).
    void reset();
    uint8_t index() const { return index_; }
    // [B] Dallas DS12887 rév. 022798, p. 1 : ses 64 octets de plus que le DS1287 se
    // choisissent par AD6 ; déduit : le DS1287 n'a que six bits d'adresse utiles. [F] Les
    // miroirs au-delà de $3F restent à mesurer sur la carte Falcon.
    void select(uint8_t index) { index_ = index & 0x3F; }
    uint8_t read(Rtc* clock);
    void write(uint8_t value, Rtc* clock);
    std::string batteryImage() const;
    bool loadBatteryImage(std::string_view hex);
    // Registres et drapeaux (lot K) ; le calendrier lui-même est dans Rtc.
    void serialize(StateArchive& ar);
    // Octet de la RAM sans effet de bord (l'index sélectionné ne bouge pas).
    uint8_t byte(unsigned i) const { return bytes_[i & 63]; }
    // Mot vidéo de démarrage (octets 28-29, Vsetmode) posé avec la somme de contrôle
    // ($0E-$3D, cf. factoryImage). Configuration de l'hôte (--desk-mode), avant le boot.
    void setBootVideoMode(uint16_t mode);

private:
    static std::array<uint8_t, 64> factoryImage();
    bool running() const;
    bool dividerRunning() const { return (bytes_[10] & 0x70) == 0x20; }
    uint8_t encode(int number) const;
    int decode(uint8_t value) const;
    void catchUp(Rtc* clock);
    void daylightSaving(Rtc* clock, int64_t from, int64_t& to);
    // Copie interne (le décompte) et copie utilisateur (ce que lit le logiciel) : [B] DS12887
    // p. 7, « UPDATE CYCLE ». Copie interne : le calendrier Rtc tant que DV = 010, `stopped_`
    // quand la chaîne est arrêtée. Copie utilisateur : l'interne, sauf sous SET où elle est
    // figée dans `held_` et reçoit les écritures (`userWritten_`).
    Rtc::DateTime internal(Rtc* clock) const;
    Rtc::DateTime userCopy(Rtc* clock) const;
    void setInternal(Rtc* clock, const Rtc::DateTime& t);
    std::array<uint8_t, 64> bytes_{};
    uint8_t index_ = 0;
    Rtc::DateTime held_{};
    Rtc::DateTime stopped_{};
    bool userWritten_ = false;
    // Drapeaux du registre C et repères du dernier rattrapage : secondes linéaires du
    // calendrier et tic du quartz 32 768 Hz. Sans repère (synced_ faux), le rattrapage
    // suivant pose les repères sans lever de drapeau.
    uint8_t flags_ = 0;
    bool synced_ = false;
    int64_t lastSecond_ = 0;
    int64_t lastTick_ = 0;
    int32_t fallBackYear_ = -1;           // DSE : recul d'octobre déjà fait pour cette année
};
