// =============================================================================
//  DriveSoundMix.hpp — Bruits du lecteur de disquette rendus en PCM, sans dépendance.
//
//  Rend les échantillons de roms/drivesound/ pour les frontends. Le bureau
//  utilise une sortie hôte indépendante de l'audio de la machine.
//
//  · Le ronron SUIT l'état du moteur (setMotor, appelé à chaque trame entendue) plutôt
//    que les événements MotorOn/MotorOff : après une reprise d'état ou un retour
//    arrière, il est juste sans qu'aucun événement ne soit rejoué.
//  · Les pas et les déplacements de tête sont des événements (onEvent) : l'appelant
//    ne les transmet que pour les trames ENTENDUES, si bien que l'exécution anticipée
//    ne les fait pas sonner deux fois.
//
//  Cosmétique : rien de ceci n'entre dans l'état de la machine.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "io/Fdc.hpp"   // FdcSound

namespace neost {

class DriveSoundMix {
public:
    // Deux jeux d'échantillons, reconnus aux noms de leurs fichiers :
    //  · Steem SSE (roms/drivesound/epson_smd480l, défaut) : drive_spin, drive_startup,
    //    drive_seek, drive_click ;
    //  · MAME, lecteur 3"½ (roms/drivesound/mame_35) : 35_spin_loaded (boucle),
    //    35_spin_start_loaded, 35_spin_end (arrêt du moteur), 35_step_1_1 et quatre
    //    déplacements de tête, 35_seek_2ms, _6ms, _12ms et _20ms (période des pas).
    enum class Set { None, Steem, Mame };
    static Set detect(const std::string& dir);
    // Sous-dossier de roms/drivesound/ d'un jeu, et nom du réglage drivesound_set=.
    static const char* folder(Set s);
    static const char* name(Set s);
    static Set fromName(const std::string& name);   // inconnu : Steem

    // Charge le jeu de `dir` (.wav PCM 8 ou 16 bits, mono ou stéréo), rééchantillonné à
    // `rate`. Faux si aucun fichier.
    bool load(const std::string& dir, uint32_t rate);
    bool loaded() const { return !spin_.empty() || !startup_.empty() || !seek_.empty() || !click_.empty() || !seekBy_[1].empty(); }
    Set set() const { return set_; }
    // Échantillons chargés (autotests) : ronron, démarrage, pas, arrêt, déplacement joué.
    std::size_t spinFrames() const { return spin_.size(); }
    std::size_t startupFrames() const { return startup_.size(); }
    std::size_t clickFrames() const { return click_.size(); }
    std::size_t stopFrames() const { return stop_.size(); }
    std::size_t seekFrames() const { return set_ == Set::Mame ? seekBy_[seekIdx_].size() : seek_.size(); }
    // Période des pas pour le déplacement de tête du jeu MAME (le plus proche des quatre),
    // à appeler du fil de mix().
    // Le FDC ne la transmet pas : 6 ms par défaut, soit 80 pistes en un quart de seconde,
    // l'ordre d'un RESTORE au taux de 3 ms du TOS.
    void setSeekStepMs(int ms);
    int seekStepMs() const { return seekMs_; }

    // Trame de l'hôte qui a fait tourner plusieurs trames de l'Atari (chargement ou démarrage
    // accéléré), à appeler avant onEvent : pendant un tour de disque, un seul tic d'index et un
    // seul bruit de tête par tour ENTENDU. Sinon les événements de huit trames sonnaient dans
    // une seule, et le lecteur semblait tourner huit fois trop vite.
    void hurry() { hurriedUntil_ = clock_ + revolution_; }
    void onEvent(FdcSound e);
    void setMotor(bool on);
    // Ajoute `frames` échantillons stéréo entrelacés à `stereo`, au gain `gain`.
    void mix(float* stereo, int frames, float gain, double speed = 1.0);
    void reset();

    // Lecture d'un WAV PCM en flottants mono au débit `rate` (autotests).
    static bool readWav(const std::string& path, uint32_t rate, std::vector<float>& out);

private:
    struct Voice { const std::vector<float>* pcm; double pos; float gain; };
    std::vector<float> spin_, startup_, seek_, click_, stop_;
    std::vector<float> seekBy_[4];          // MAME : 2, 6, 12 et 20 ms
    Set set_ = Set::None;
    int seekMs_ = 6, seekIdx_ = 1;
    std::vector<Voice> voices_;
    // Temps rendu, en échantillons : il cadence les bruits d'un chargement accéléré.
    int64_t clock_ = 0, hurriedUntil_ = -1, indexFree_ = 0, headFree_ = 0;
    int64_t revolution_ = 0;                // un tour à 300 tr/min
    bool motor_ = false;
    double spinPos_ = 0;
    float motorRamp_ = 1.0f;
    float motorLevel_ = 0.0f;   // rampe d'entrée et de sortie du ronron (pas de clic)
    float mixGain_ = 1.0f;      // rampe du volume de présentation
};

}  // namespace neost
