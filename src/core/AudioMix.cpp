// =============================================================================
//  AudioMix.cpp — cf. AudioMix.hpp. L'ORDRE des étapes est le contrat : il vient
//  de Hatari (dmaSnd.c) et a été calé contre des WAV oracles. Ne pas réordonner.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/AudioMix.hpp"

#include "core/Crossbar.hpp"
#include "core/DmaSound.hpp"
#include "core/YM2149.hpp"

namespace neost {

float* mixEmulatedFrame(YM2149& psg, DmaSound* dma, bool dmaOn,
                        uint32_t frames, uint32_t sampleRate, int64_t frameCycles,
                        FrameMixBuffers& buf, float ymGain, float dmaGain,
                        const FalconAudio* falcon) {
    if (frames == 0) {                      // rien à rendre : on DRAINE quand même les
        psg.clearEvents();                  // horodatages, sinon ils s'empilent sans fin
        if (dma) dma->clearEvents();
        if (falcon && falcon->crossbar) falcon->crossbar->discardAudio(falcon->t1);
        return nullptr;
    }
    if (buf.ym.size() < frames)         buf.ym.assign(frames, 0.0f);
    if (buf.st.size() < 2u * frames)    buf.st.assign(2u * frames, 0.0f);
    float* ym = buf.ym.data();
    float* st = buf.st.data();

    // (1) PSG en REJOUANT ses écritures horodatées : c'est cette étape qui rend les
    //     modulations sous-trame — digidrums (volume écrit à plusieurs kHz) et
    //     sync-buzzer. Lire les registres « en direct » les aplatit.
    psg.synthesizeFrame(ym, frames, sampleRate, frameCycles);
    if (ymGain != 1.0f) for (uint32_t i = 0; i < frames; ++i) ym[i] *= ymGain;   // fader YM

    if (falcon && falcon->crossbar) {
        // Falcon : ADC (YM) + matrice → DAC, gain et atténuation du codec (Crossbar::render).
        if (dma) dma->clearEvents();
        // Le fader DMA de l'interface n'a pas d'équivalent ici : le DAC mêle déjà toutes
        // les sources de la matrice.
        if (falcon->audioIn && falcon->t1 > falcon->t0) {
            // Entrée « Audio In », mêlée au PSG avant le codec (Machine::falconAudioIn).
            const int64_t span = falcon->t1 - falcon->t0;
            for (uint32_t i = 0; i < frames; ++i)
                ym[i] += falcon->audioIn(falcon->t0 + span * int64_t(i) / int64_t(frames));
        }
        const auto output = Crossbar::Output(falcon->output <= 2 ? falcon->output : 0);
        falcon->crossbar->render(st, ym, frames, falcon->t0, falcon->t1, output);
        if (output == Crossbar::Output::Headphone)
            falcon->crossbar->applyHeadphoneResponse(st, frames, sampleRate);
    } else if (dmaOn && dma) {
        // (2) DMA STE horodaté → L/R ; le fader DMA est appliqué DANS mixSegment, sur la
        //     seule voie DMA — le YM et le bit de mixage LMC (YM+DMA / DMA seul) restent
        //     fidèles (un « YM ajouté après coup » l'aurait réveillé quand le LMC le coupe).
        dma->mixStereo(st, ym, frames, sampleRate, frameCycles, dmaGain);
        dma->applyHpfStereo(st, frames);                          // (2b) HPF sous-sonique du MIX
        const float gL = dma->gainLeft(), gR = dma->gainRight();  // (3) volume maître × G/D
        if (gL != 1.0f || gR != 1.0f)
            for (uint32_t i = 0; i < frames; ++i) { st[2 * i] *= gL; st[2 * i + 1] *= gR; }
        dma->applyToneStereo(st, frames, sampleRate);             // (4) basses/aigus LMC1992
    } else {
        if (dma) dma->clearEvents();        // machine sans DMA : drainer quand même
        for (uint32_t i = 0; i < frames; ++i) { st[2 * i] = ym[i]; st[2 * i + 1] = ym[i]; }
    }
    if (falcon && falcon->lineIn && falcon->output == 0 && falcon->t1 > falcon->t0) {
        // Sortie ligne d'un lecteur de CD externe, mêlée au même amplificateur que la sortie
        // ligne (TT) ou casque (Falcon) de la machine. Falcon : niveaux du Toolkit, déjà appliqués par
        // Machine::wireCdRoms. [F] TT : même pleine échelle que la machine ; tranché par : le niveau
        // efficace de ses prises RCA.
        const int64_t span = falcon->t1 - falcon->t0;
        for (uint32_t i = 0; i < frames; ++i) {
            float l, r;
            falcon->lineIn(falcon->t0 + span * int64_t(i) / int64_t(frames), l, r);
            st[2 * i] += l;
            st[2 * i + 1] += r;
        }
    }
    if (falcon && !falcon->crossbar && falcon->output == 2) {
        // TT030, haut-parleur interne écouté.
        // [B] Atari TT030 Field Service Manual C302483-001 rév. B, § 2.3.2 et 2.3.2.2 : le PSG
        //     et le son DMA, mêlés, passent par le LMC1992 vers les deux prises RCA « as well as
        //     the internal speaker ».
        // [B] Atari, schéma TT030/32 C301762-001 (cartouche REV « 1 », 7 mai 1990), SHA-256
        //     e9c28f0e…, f. 3 : IOA6 (br. 15) du YM2149 U302 → net XSPKON « (8) », sans
        //     inversion ; f. 8 : XSPKON sur les deux entrées (br. 5, 6) de U306B 74LS02, donc
        //     un inverseur, → R838 4,7 k → base de Q802 2N3904, émetteur à la masse, collecteur
        //     au pied de l'étage push-pull Q801/Q804 du haut-parleur J803. Déduction : PA6 = 0 →
        //     Q802 conduit → haut-parleur actif ; PA6 = 1 → étage sans retour de masse, muet.
        //     XSPKON actif bas, comme au Falcon (Crossbar::setSpeakerGate).
        // [C] TOS 3.06 UK $E000BA (chemin de remise à zéro) : registre 7 = $C0, registre 14 =
        //     $07, PA6 = 0 ; aucune routine de la ROM ne met PA6 à 1 (accès au port A relevés :
        //     $E029FC/$E02A18 PA3, $E02D2A PA7, $E043AC PA0-2, Giaccess $E03824). Le haut-parleur
        //     sert donc sous TOS avec PA6 = 0.
        // Le TT030 Hardware Reference Manual (juin 1990) p. 25 du PDF, « *Speaker Disable
        //     (0 disables internal speaker) », dit l'inverse : écarté. [D] Hatari psg.c:422-460
        //     @ 36a8acf0 ne modélise pas cette coupure sur TT.
        // [F] Un haut-parleur : la moyenne des deux voies ([B] f. 8, R827/R835 de 1 kΩ sur
        //     C848) ; le niveau du port A est pris à la fin de la trame, pas à la date de
        //     l'écriture. Tranché par : un relevé du basculement en cours de son.
        const bool on = (psg.portALines() & 0x40) == 0;
        for (uint32_t i = 0; i < frames; ++i) {
            const float m = on ? 0.5f * (st[2 * i] + st[2 * i + 1]) : 0.0f;
            st[2 * i] = st[2 * i + 1] = m;
        }
    }
    return st;
}

}  // namespace neost
