// =============================================================================
//  AviWriter — un fichier AVI 1.0 : images JPEG (MJPG) et son PCM 16 bits stéréo.
//
//  [B] Microsoft, « AVI RIFF File Reference » (learn.microsoft.com, directshow) : RIFF 'AVI ', LIST 'hdrl'
//  (avih, strl vidéo et son), LIST 'movi' (00dc, 01wb), idx1. Un bloc 00dc vide répète l'image précédente.
//  Logique pure, testée par neost-selftest (tests/media_ui_logic.cpp).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace neost {

class AviWriter {
public:
    AviWriter() = default;
    ~AviWriter() { close(); }
    AviWriter(const AviWriter&) = delete;
    AviWriter& operator=(const AviWriter&) = delete;

    // Cadence = num / den images par seconde.
    bool open(const std::string& path, int w, int h, uint32_t num, uint32_t den, uint32_t sampleRate);
    bool isOpen() const { return f_ != nullptr; }
    bool video(const uint8_t* jpeg, std::size_t n);              // n = 0 : répète l'image précédente
    bool audio(const int16_t* stereo, std::size_t frames);
    // Index et tailles définitives ; faux si une écriture a échoué depuis l'ouverture. Sans appel, les lecteurs
    // tolérants (VLC, ffmpeg) relisent quand même les images.
    bool close();
    uint64_t bytes() const { return bytes_; }
    uint32_t frames() const { return frames_; }

private:
    struct Entry { char id[4]; uint32_t flags, offset, size; };
    void put(const void* p, std::size_t n);
    void u32(uint32_t v);
    void u16(uint16_t v);
    void header();
    bool chunk(const char* id, const void* p, std::size_t n, bool key);

    std::FILE* f_ = nullptr;
    bool ok_ = true;
    int w_ = 0, h_ = 0;
    uint32_t num_ = 50, den_ = 1, rate_ = 48000, frames_ = 0, samples_ = 0, largest_ = 0;
    uint64_t bytes_ = 0;
    uint32_t moviBytes_ = 0;
    std::vector<Entry> index_;
};

}  // namespace neost
