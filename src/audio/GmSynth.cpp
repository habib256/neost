// =============================================================================
//  GmSynth.cpp — cf. GmSynth.hpp. Seule unité qui instancie TinySoundFont.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "audio/GmSynth.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>

#define TSF_IMPLEMENTATION
#include "tsf.h"

GmSynth::GmSynth() = default;
GmSynth::~GmSynth() { close(); }

bool GmSynth::available() { return true; }

namespace {
void controlChange(tsf* synth, int channel, int controller, int value) {
    if (controller != 121) {
        tsf_channel_midi_control(synth, channel, controller, value);
        return;
    }
    // MIDI Association RP-015, « Response to Reset All Controllers ».
    // Volume, pan, banque et valeurs des paramètres enregistrés sont conservés.
    tsf_channel_set_pitchwheel(synth, channel, 8192);
    tsf_channel_set_sustain(synth, channel, 0);
    tsf_channel_midi_control(synth, channel, 11, 127);  // Expression MSB/LSB
    tsf_channel_midi_control(synth, channel, 43, 127);
    tsf_channel_midi_control(synth, channel, 101, 127); // RPN Null (7F 7F)
    tsf_channel_midi_control(synth, channel, 100, 127);
}

// Où chercher une banque quand `sf` n'aboutit pas : les emplacements standards des
// distributions (Arch/CachyOS puis Debian/Ubuntu). `default.sf2` est le lien que
// pose le paquet soundfont d'Arch — priorité au choix de l'utilisateur système.
const char* const kSystemDirs[] = {
    "/usr/share/soundfonts", "/usr/share/sounds/sf2", "/usr/local/share/soundfonts",
};

bool isSf2(const std::filesystem::path& p) {
    std::string e = p.extension().string();
    std::transform(e.begin(), e.end(), e.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return e == ".sf2";
}

// Les .sf2 d'un dossier, par ordre de nom (déterministe : le même dossier donne
// toujours la même banque).
std::vector<std::filesystem::path> sf2In(const std::filesystem::path& dir) {
    std::vector<std::filesystem::path> out;
    std::error_code ec;
    for (const auto& e : std::filesystem::directory_iterator(dir, ec))
        if (e.is_regular_file(ec) && isSf2(e.path())) out.push_back(e.path());
    std::sort(out.begin(), out.end());
    return out;
}
} // namespace

bool GmSynth::open(const std::string& sf, uint32_t outputRate) {
    close();
    rate_ = outputRate;
    namespace fs = std::filesystem;
    std::error_code ec;

    std::vector<fs::path> candidates;
    if (!sf.empty()) {
        if (fs::is_directory(sf, ec)) for (auto& p : sf2In(sf)) candidates.push_back(p);
        else candidates.push_back(sf);
    }
    for (const char* d : kSystemDirs) {
        if (fs::is_regular_file(fs::path(d) / "default.sf2", ec)) candidates.push_back(fs::path(d) / "default.sf2");
        if (fs::is_directory(d, ec)) for (auto& p : sf2In(d)) candidates.push_back(p);
    }

    tsf* f = nullptr;
    fs::path loaded;
    for (const fs::path& p : candidates)
        if ((f = tsf_load_filename(p.string().c_str())) != nullptr) { loaded = p; break; }
    if (!f) {
        error_ = "no usable SoundFont (.sf2) — looked in \"" + sf +
                 "\" then the system folders; put TimGM6mb.sf2 (or any GM bank) in roms/gm/";
        return false;
    }
    tsf_set_output(f, TSF_STEREO_INTERLEAVED, int(outputRate), 0.0f);
    // Un Note On peut être le premier message sur chacun des 16 canaux.
    // Canal 10 = percussions (banque SF2 128), les autres démarrent au piano.
    for (int channel = 0; channel < 16; ++channel)
        tsf_channel_set_bank_preset(f, channel, channel == 9 ? 128 : 0, 0);
    synth_ = f;
    sfName_ = loaded.filename().string();
    std::fprintf(stderr, "[gm] General MIDI synth started (TinySoundFont, %s, %d presets)\n",
                 loaded.string().c_str(), tsf_get_presetcount(f));
    replayHeld();
    return true;
}

void GmSynth::close() {
    if (synth_) { tsf_close(static_cast<tsf*>(synth_)); synth_ = nullptr; }
    pending_.clear(); sfName_.clear();
    parser_.reset();
}

// -----------------------------------------------------------------------------
//  Octets → événements datés (attente du rendu de la trame)
// -----------------------------------------------------------------------------
namespace { constexpr std::size_t kMaxPending = 8192; }   // même filet que Mt32Synth

void GmSynth::byteAt(uint8_t b, int64_t cycle) {
    curCycle_ = cycle;
    parser_.byte(b, [this](const uint8_t* msg, int len) {
        if (msg[0] >= 0xF0 || len > 3) return;           // système/SysEx : rien pour un synthé GM
        if (!synth_) { hold(msg, len); return; }
        if (pending_.size() >= kMaxPending) return;
        Event ev; ev.cycle = curCycle_; ev.len = len;
        for (int i = 0; i < len; ++i) ev.msg[i] = msg[i];
        pending_.push_back(ev);
    });
}

void GmSynth::clearEvents() { pending_.clear(); }

void GmSynth::panic() {
    if (!synth_) {
        // Fermé : aucune note ne sonne ; seuls les contrôleurs retenus reviennent au repos.
        if (!anyHeld_) return;
        for (int ch = 0; ch < 16; ++ch) {
            const uint8_t reset[3] = {uint8_t(0xB0 | ch), 121, 0};
            hold(reset, 3);
        }
        return;
    }
    tsf* f = static_cast<tsf*>(synth_);
    // Les événements datés de la trame en cours sont joués d'abord par render ; la
    // panique arrive entre deux trames (requête de l'interface), la file est vide.
    for (int ch = 0; ch < 16; ++ch) {
        tsf_channel_sounds_off_all(f, ch);              // CC 120 All Sound Off : coupe net
        controlChange(f, ch, 121, 0);                   // CC 121 Reset All Controllers (pédale comprise)
        tsf_channel_note_off_all(f, ch);                // CC 123 All Notes Off
    }
}

void GmSynth::apply(const uint8_t* msg, int len) {
    tsf* f = static_cast<tsf*>(synth_);
    const int ch = msg[0] & 0x0F;
    switch (msg[0] & 0xF0) {
    case 0x80: tsf_channel_note_off(f, ch, msg[1]); break;
    case 0x90:
        if (len >= 3 && msg[2]) tsf_channel_note_on(f, ch, msg[1], float(msg[2]) / 127.0f);
        else tsf_channel_note_off(f, ch, msg[1]);        // vélocité 0 = note off (usage courant)
        break;
    case 0xB0: if (len >= 3) controlChange(f, ch, msg[1], msg[2]); break;
    case 0xC0: tsf_channel_set_presetnumber(f, ch, msg[1], ch == 9); break;
    case 0xE0: if (len >= 3) tsf_channel_set_pitchwheel(f, ch, (int(msg[2]) << 7) | msg[1]); break;
    default: break;                                      // $A0/$D0 : TSF ne module pas la pression
    }
}

// -----------------------------------------------------------------------------
//  Réglages de voie reçus synthé fermé
// -----------------------------------------------------------------------------
//  La page web ne télécharge la banque (5,7 Mo) qu'au premier octet MIDI : un
//  programme envoie souvent ses Program Change et son volume au démarrage, avant
//  l'arrivée de la banque. On retient ces réglages et open() les applique ; les notes
//  de l'attente sont perdues, aucune ne reste donc tenue faute de son Note Off.
//  RPN : seule la plage du pitch bend (RPN 0, CC 6) compte pour TSF ; elle est retenue
//  à part, puisque CC 6 ne vaut que pour le RPN choisi à ce moment-là.
void GmSynth::hold(const uint8_t* msg, int len) {
    Held& h = held_[msg[0] & 0x0F];
    switch (msg[0] & 0xF0) {
    case 0xB0:
        if (len < 3) return;
        if (msg[1] == 121) {                             // même repos que controlChange
            h.bend = -1; h.cc[64] = 0; h.cc[11] = 127; h.cc[43] = 127;
            h.cc[101] = 127; h.cc[100] = 127;
        } else if (msg[1] == 6) {
            if (h.cc[101] == 0 && h.cc[100] == 0) h.cc[6] = msg[2];   // plage du bend
        } else if (msg[1] == 38 || msg[1] >= 120) {
            return;                                      // LSB de donnée, messages de mode
        } else {
            h.cc[msg[1]] = msg[2];
        }
        break;
    case 0xC0: h.program = msg[1]; break;
    case 0xE0: if (len >= 3) h.bend = int16_t((msg[2] << 7) | msg[1]); break;
    default: return;                                     // notes, pression : rien à retenir
    }
    anyHeld_ = true;
}

void GmSynth::replayHeld() {
    if (!anyHeld_ || !synth_) return;
    for (int ch = 0; ch < 16; ++ch) {
        Held& h = held_[ch];
        const uint8_t st = uint8_t(0xB0 | ch);
        for (int cc = 0; cc < 120; ++cc) {
            if (cc == 6 || cc == 100 || cc == 101 || h.cc[cc] < 0) continue;
            const uint8_t m[3] = {st, uint8_t(cc), uint8_t(h.cc[cc])};
            apply(m, 3);
        }
        if (h.cc[6] >= 0) {                              // RPN 0 puis sa donnée
            for (const uint8_t m2 : {uint8_t(101), uint8_t(100)}) {
                const uint8_t m[3] = {st, m2, 0};
                apply(m, 3);
            }
            const uint8_t m[3] = {st, 6, uint8_t(h.cc[6])};
            apply(m, 3);
        }
        for (const int cc : {101, 100})                  // dernier RPN choisi
            if (h.cc[cc] >= 0) {
                const uint8_t m[3] = {st, uint8_t(cc), uint8_t(h.cc[cc])};
                apply(m, 3);
            }
        if (h.program >= 0) {
            const uint8_t m[2] = {uint8_t(0xC0 | ch), uint8_t(h.program)};
            apply(m, 2);
        }
        if (h.bend >= 0) {
            const uint8_t m[3] = {uint8_t(0xE0 | ch), uint8_t(h.bend & 0x7F), uint8_t(h.bend >> 7)};
            apply(m, 3);
        }
        h = Held();
    }
    anyHeld_ = false;
}

// -----------------------------------------------------------------------------
//  Rendu d'une trame : le bloc est DÉCOUPÉ aux dates des messages
// -----------------------------------------------------------------------------
void GmSynth::render(float* lr, int frames, int64_t frameStartCycle, int64_t frameCycles) {
    if (!synth_ || frames <= 0) { pending_.clear(); return; }
    tsf* f = static_cast<tsf*>(synth_);
    if (int(scratch_.size()) < 2 * frames) scratch_.resize(std::size_t(2 * frames));
    std::fill(scratch_.begin(), scratch_.begin() + 2 * frames, 0.0f);
    int done = 0;
    for (const Event& ev : pending_) {
        double off = frameCycles > 0 ? double(ev.cycle - frameStartCycle) / double(frameCycles) * frames : 0.0;
        const int at = std::max(done, std::min(frames - 1, int(off)));
        if (at > done) { tsf_render_float(f, scratch_.data() + 2 * done, at - done, 0); done = at; }
        apply(ev.msg, ev.len);
    }
    pending_.clear();
    if (done < frames) tsf_render_float(f, scratch_.data() + 2 * done, frames - done, 0);
    for (int i = 0; i < 2 * frames; ++i) lr[i] += scratch_[std::size_t(i)] * gain_;
}
