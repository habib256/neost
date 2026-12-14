#pragma once

#include "core/YM2149.hpp"
#include <array>
#include <cstdio>
#include <vector>

// YM6 sans entrelacement ni échantillons. Contrat de lecture vérifié dans
// [D] AtariAudio @99ce882d, src/YmRenderer.cpp:119-162,560-566,645-650.
class YmDump {
public:
    explicit YmDump(const YM2149& psg) : writes_(psg.shapeWrites()) {}

    void capture(const YM2149& psg, int hz) {
        auto regs = psg.regs_;
        // $ff garde l'enveloppe en cours. Amorcer la première trame même si
        // l'enregistrement commence au milieu d'un état restauré.
        if (!frames_.empty() && writes_ == psg.shapeWrites()) regs[13] = 0xff;
        writes_ = psg.shapeWrites();
        regs[14] = regs[15] = 0;  // emplacements d'effets YM6, pas les ports A/B
        frames_.push_back(regs);
        if (rate_ && rate_ != hz) changed_ = true;
        rate_ = hz;
        clock_ = psg.ym250Hz() * 8;
    }

    bool save(const char* path) const {
        if (frames_.empty() || frames_.size() > UINT32_MAX || rate_ <= 0 || rate_ > 65535)
            return false;
        if (changed_)
            std::fprintf(stderr, "[headless] YM6 uses the final rate (%d Hz) for all frames\n", rate_);
        std::FILE* f = std::fopen(path, "wb");
        if (!f) return false;
        auto be16 = [f](uint16_t v) { std::fputc(v >> 8, f); std::fputc(v & 255, f); };
        auto be32 = [&](uint32_t v) { be16(v >> 16); be16(v & 65535); };
        std::fputs("YM6!LeOnArD!", f);
        be32(uint32_t(frames_.size()));
        be32(0); be16(0);  // attributs, nombre de digidrums
        be32(clock_); be16(uint16_t(rate_));
        be32(0); be16(0);  // boucle, extension
        static constexpr char info[] = "NeoST capture\0\0NeoST";
        std::fwrite(info, 1, sizeof info, f);
        const auto n = std::fwrite(frames_.data(), sizeof frames_[0], frames_.size(), f);
        std::fputs("End!", f);
        const bool ok = !std::ferror(f) && n == frames_.size();
        return std::fclose(f) == 0 && ok;
    }

private:
    std::vector<std::array<uint8_t, 16>> frames_;
    uint64_t writes_;
    uint32_t clock_ = 0;
    int rate_ = 0;
    bool changed_ = false;
};
