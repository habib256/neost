#pragma once
// =============================================================================
//  ShifterPixels — le Shifter du ST et du STE, au pas de 32 MHz : mots reçus → indices de couleur.
//
//  Sert aux lignes que la recopie par décalages ne sait pas dire : résolution changée en pleine ligne (basse à
//  gauche, moyenne à droite), scroll écrit entre les deux. Le Shifter ne connaît ni « ligne » ni « groupe » :
//  il reçoit des mots (LOAD), compte des pixels, et recharge ses quatre registres quand quatre mots sont là ET que
//  son compteur de pixels vaut 15. En changeant d'horloge (8, 16 ou 32 MHz), la résolution déplace ce rendez-vous.
//
//  [D-schéma] logique relevée par Jorge Cwik (ijor) sur la puce décapsulée (atari-forum t=29658).
//  [D-RTL] transcription de gstshifter.v et shifter_video.v @ 4a6db7cc (extern/mistery/gstmcu), © 2013-2015 Till
//          Harbaum, © 2019 Gyorgy Szombathelyi, GPL v3 ou ultérieure. Même ordre d'évaluation, bascules comprises ;
//          rejeu signal par signal : tools/run_stcpu_shifter.py.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST. GPL v3.
// =============================================================================
#include <cstdint>

namespace neost {

class ShifterPixels {
public:
    // Entrées du Shifter pendant une période de 32 MHz.
    struct In {
        bool     de   = false;     // Display Enable
        bool     load = false;     // niveau de LOAD (DCYC_N) : le front montant prend `din`
        uint16_t din  = 0;
        uint8_t  mode = 0;         // $FF8260 vu par le Shifter : 0 basse, 1 moyenne, 2 haute
        uint8_t  scroll = 0;       // $FF8264/65, 0 à 15 ; 0 sur ST
        bool     ink  = false;     // bit 0 de la couleur 0 : ce qui entre en queue des registres en haute résolution
    };

    // Avance d'une période et rend l'indice de couleur (0-15 ; 0-3 en moyenne) présenté à la palette. Le front
    // montant voit les entrées de la période précédente, le front descendant celles de la nouvelle.
    uint8_t step(const In& now) {
        // --- front montant : décaleurs du scroll fin, commande de rechargement
        const In&  in   = prev_;
        const bool mid  = in.mode == 1, mono = in.mode == 2;
        const bool rise = in.load && !loadD_;
        bool loadD1 = loadD1Reg_;
        if (!in.de) loadD1 = false; else if (rise) loadD1 = true;
        uint8_t delay = delayReg_;
        if (!reloadDelayN_) delay = 0; else if (rise) delay = uint8_t(8 | (delay >> 1));
        if (clockEnable(in.mode)) {
            for (int k = 4; k > 0; --k) pipe_[k] = pipe_[k - 1];
            pipe_[0] = mid ? uint8_t(shown_ & 3) : shown_;
            const bool    reload0 = reload_, pxEn0 = pxCtrEn_;
            const uint8_t pix0 = pixCntr_, ci = colorIndex();
            for (int p = 0; p < 4; ++p) tail_[p] = uint16_t(((ci >> p) & 1) << 14 | tail_[p] >> 1);
            stepScrollWindow(in.de, reload0, mid, mono);
            if (reload0 && pix0 != 15) pxCtrEn_ = loadD2_;
            loadD2_ = loadD1;
            if (loadD1) pxCtrEn_ = true;
            pixCntr_ = pxEn0 ? uint8_t((pix0 + 1) & 15) : uint8_t(4);
            reloadDelayN_ = !reload0;
            reload_ = pix0 == 15;
        }
        if (!(delay & 1) && !(in.scroll && !in.de)) reload_ = false;
        loadD1Reg_ = loadD1;
        delayReg_  = delay;
        loadD_     = in.load;
        t_ = uint8_t((t_ + 1) & 3);

        // --- front descendant : registres à décalage, chargés si le rechargement vient d'être décidé
        uint16_t next[4] = { out_[0], out_[1], out_[2], out_[3] };
        if (now.load && !loadD_) { next[0] = out_[1]; next[1] = out_[2]; next[2] = out_[3]; next[3] = now.din; }
        stepShiftArray(now.mode, now.ink, next);
        prev_ = now;
        return shown_ = shiftedIndex(now, colorIndex());
    }
    // Quatre périodes d'un coup, en basse résolution, quand les entrées ne changent qu'à la première et que
    // l'horloge est en phase 1 : l'horloge de pixels ne valide alors que la première période (commande) et la
    // dernière (décalage). Même état final que quatre step() : tests/shifter_pixels_logic.cpp.
    bool canStepLow4(const In& now) const { return t_ == 1 && now.mode == 0 && prev_.mode == 0; }
    void stepLow4(const In& now) {
        // Première période : front montant validé, entrées précédentes ; mot pris au front descendant.
        for (int k = 4; k > 0; --k) pipe_[k] = pipe_[k - 1];
        pipe_[0] = shown_;
        bool rise = prev_.load && !loadD_;
        bool loadD1 = prev_.de && (rise || loadD1Reg_);
        uint8_t delay = !reloadDelayN_ ? uint8_t(0) : rise ? uint8_t(8 | (delayReg_ >> 1)) : delayReg_;
        const bool    reload0 = reload_, pxEn0 = pxCtrEn_;
        const uint8_t pix0 = pixCntr_;
        const uint8_t ci = colorIndex();
        for (int p = 0; p < 4; ++p) tail_[p] = uint16_t(((ci >> p) & 1) << 14 | tail_[p] >> 1);
        stepScrollWindow(prev_.de, reload0, false, false);
        if (reload0 && pix0 != 15) pxCtrEn_ = loadD2_;
        loadD2_ = loadD1;
        if (loadD1) pxCtrEn_ = true;
        pixCntr_ = pxEn0 ? uint8_t((pix0 + 1) & 15) : uint8_t(4);
        reloadDelayN_ = !reload0;
        reload_ = pix0 == 15 && ((delay & 1) || (prev_.scroll && !prev_.de));
        loadD_ = prev_.load;
        if (now.load && !loadD_) { out_[0] = out_[1]; out_[1] = out_[2]; out_[2] = out_[3]; out_[3] = now.din; }
        // Deuxième période : le front de LOAD atteint la commande ; les deux dernières ne changent plus rien.
        rise   = now.load && !loadD_;
        loadD1 = now.de && (rise || loadD1);
        delay  = !reloadDelayN_ ? uint8_t(0) : rise ? uint8_t(8 | (delay >> 1)) : delay;
        if (!(delay & 1) && !(now.scroll && !now.de)) reload_ = false;
        loadD1Reg_ = loadD1; delayReg_ = delay; loadD_ = now.load;
        if (reload_) for (int p = 0; p < 4; ++p) shc_[p] = out_[p];
        else         for (int p = 0; p < 4; ++p) shc_[p] = uint16_t(shc_[p] << 1);
        prev_  = now;
        shown_ = shiftedIndex(now, colorIndex());
    }
    bool sameState(const ShifterPixels& o) const {
        for (int p = 0; p < 4; ++p) if (out_[p] != o.out_[p] || shc_[p] != o.shc_[p] || tail_[p] != o.tail_[p]) return false;
        for (int k = 0; k < 5; ++k) if (pipe_[k] != o.pipe_[k]) return false;
        return shown_ == o.shown_ && t_ == o.t_ && delayReg_ == o.delayReg_ && pixCntr_ == o.pixCntr_
            && winCntr_ == o.winCntr_ && loadD_ == o.loadD_ && loadD1Reg_ == o.loadD1Reg_ && loadD2_ == o.loadD2_
            && pxCtrEn_ == o.pxCtrEn_ && reload_ == o.reload_ && reloadDelayN_ == o.reloadDelayN_ && winEn_ == o.winEn_;
    }
    // État complet, borné : les compteurs servent d'indices et de décalages.
    template <class Archive> void serialize(Archive& ar) {
        for (int p = 0; p < 4; ++p) { ar(out_[p]); ar(shc_[p]); ar(tail_[p]); }
        for (uint8_t& p : pipe_) { ar(p); ar.check(p < 16, "ShifterPixels::pipe_"); }
        ar(shown_); ar(t_); ar(delayReg_); ar(pixCntr_); ar(winCntr_);
        ar.check(shown_ < 16 && t_ < 4 && delayReg_ < 16 && pixCntr_ < 16 && winCntr_ < 64, "ShifterPixels: counters");
        ar(loadD_); ar(loadD1Reg_); ar(loadD2_); ar(pxCtrEn_); ar(reload_); ar(reloadDelayN_); ar(winEn_);
        ar(prev_.de); ar(prev_.load); ar(prev_.din); ar(prev_.mode); ar(prev_.scroll); ar(prev_.ink);
        ar.check(prev_.mode < 4 && prev_.scroll < 16, "ShifterPixels: inputs");
    }
    // Indice dont la couleur sort sur R, G, B : cinq étages après step(), au rythme de l'horloge de pixels. Une
    // bascule de résolution accélère ou ralentit donc aussi les pixels déjà partis.
    uint8_t output() const { return pipe_[4]; }

    uint8_t colorIndex() const {
        return uint8_t((shc_[0] >> 15) | (shc_[1] >> 15) << 1 | (shc_[2] >> 15) << 2 | (shc_[3] >> 15) << 3);
    }
    void setClockPhase(uint8_t t) { t_ = uint8_t(t & 3); }
    // État laissé par des lignes ordinaires (basse résolution, 80 mots), horloge calée sur le début de ligne. Le
    // Shifter a plusieurs régimes stables : celui d'où part une image truquée décide de ses plans.
    static const ShifterPixels& settled(uint8_t phase = 1) {
        static const ShifterPixels usual = settle(1), other = settle(3);
        return phase == 3 ? other : usual;
    }

private:
    static ShifterPixels settle(uint8_t phase) {
        ShifterPixels m; m.setClockPhase(phase);
        In in;
        for (int t = 0; t < 2 * 2048; ++t) {
            const int line = t & 2047, since = line - 452;
            in.de   = line >= 432 && line < 1712;
            in.load = !(since >= 0 && since < 80 * 16 && (since & 15) < 4);
            m.step(in);
        }
        return m;
    }
    bool clockEnable(uint8_t mode) const { return mode == 2 || (mode == 1 && !(t_ & 1)) || (mode == 0 && t_ == 1); }
    void stepShiftArray(uint8_t mode, bool ink, const uint16_t next[4]) {
        if (clockEnable(mode)) {
            if (reload_) for (int p = 0; p < 4; ++p) shc_[p] = next[p];
            else {
                const bool hi = (mode & 2) != 0, notLow = mode != 0;
                const uint16_t c1 = shc_[1] >> 15, c2 = shc_[2] >> 15, c3 = shc_[3] >> 15;
                const uint16_t in3 = hi && ink, in2 = hi ? c3 : 0;
                const uint16_t in1 = hi ? c2 : (notLow ? c3 : 0), in0 = hi ? c1 : (notLow ? c2 : 0);
                shc_[0] = uint16_t(shc_[0] << 1 | in0); shc_[1] = uint16_t(shc_[1] << 1 | in1);
                shc_[2] = uint16_t(shc_[2] << 1 | in2); shc_[3] = uint16_t(shc_[3] << 1 | in3);
            }
        }
        for (int p = 0; p < 4; ++p) out_[p] = next[p];
    }
    // Colonnes partielles masquées au début et à la fin quand le scroll fin est armé.
    void stepScrollWindow(bool de, bool reload, bool mid, bool mono) {
        const uint8_t c = winCntr_; const bool e = winEn_;
        if ((c == 0 && !de) || (c == 15 && de)) winEn_ = false;
        else if (e) winCntr_ = uint8_t((de ? c + 1 : c - 1) & 63);
        if (c == 0 && de && reload) winEn_ = true;
        if (c == 15 && !de && reload) {
            winEn_ = true;
            if (mid) winCntr_ = 31;
            if (mono) winCntr_ = 63;
        }
    }
    uint8_t shiftedIndex(const In& in, uint8_t ci) const {
        if (!in.scroll) return ci;
        if (!((winCntr_ == 15 && in.de) || (winCntr_ != 0 && !in.de))) return 0;
        uint8_t r = 0;
        for (int p = 0; p < 4; ++p) r |= uint8_t(((tail_[p] >> (in.scroll - 1)) & 1) << p);
        return r;
    }

    In       prev_;
    uint16_t out_[4] = {}, shc_[4] = {}, tail_[4] = {};
    uint8_t  pipe_[5] = {}, shown_ = 0;
    uint8_t  t_ = 1, delayReg_ = 0, pixCntr_ = 4, winCntr_ = 0;
    bool     loadD_ = false, loadD1Reg_ = false, loadD2_ = false, pxCtrEn_ = false;
    bool     reload_ = false, reloadDelayN_ = false, winEn_ = false;
};

} // namespace neost
