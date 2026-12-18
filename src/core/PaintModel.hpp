// =============================================================================
//  PaintModel.hpp — le modèle de l'éditeur de dessin (gui/PaintEditor) : poser des
//  pixels dans la mémoire de l'Atari, en plans entrelacés, et savoir les reprendre.
//
//  Aucune dépendance à l'interface. Le dessin passe par `Memory` (lecture et écriture
//  d'un octet) : les tests y branchent un tableau, l'éditeur le Bus (BusMemory, en fin
//  de fichier). Chaque octet changé est noté dans un `Stroke` (adresse, avant, après) ;
//  `History` annule et rétablit des traits entiers sans jamais écraser un octet que la
//  machine a changé depuis.
//
//  Format — [B] Atari ST Hardware Specification (Atari Corp., 1985), § Video Display :
//  chaque groupe de 16 pixels tient en N mots consécutifs (N = 4, 2 ou 1 selon la
//  résolution), le mot k porte le bit k de l'index, le bit 15 est le pixel de gauche.
//  Même règle que core/BitmapView. 8 plans (TT, Falcon) suivent la même règle ; 16 = un
//  mot RGB565 par pixel (true colour du Falcon), sans palette.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

#include <array>
#include <optional>
#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Bus;
class Cpu68k;

namespace neost::paint {

// Accès d'un octet. `write` renvoie false sans rien changer hors RAM.
class Memory {
public:
    virtual ~Memory() = default;
    virtual bool read(uint32_t addr, uint8_t& v) const = 0;
    virtual bool write(uint32_t addr, uint8_t v) = 0;
};

// Une image en mémoire. `strideBytes` : la ligne entière, largeur de ligne du STE
// comprise ; le défilement fin du STE ne change pas la mémoire et n'entre pas ici.
struct Surface {
    uint32_t base = 0;
    int planes = 4;               // 1, 2, 4, 8 ou 16
    int strideBytes = 160;
    int width = 320;              // en pixels, déduite de strideBytes (makeSurface)
    int height = 200;
    uint32_t addrMask = 0xFFFFFFu;
};
// Largeur : un groupe de 16 pixels par tranche complète de 2 × plans octets.
Surface makeSurface(uint32_t base, int planes, int strideBytes, int height, uint32_t addrMask);
// Nombre d'index : 2^plans, 65 536 en 16 bits.
unsigned colorCount(int planes);
// Adresse du mot (premier plan) qui porte le pixel x de la ligne y.
uint32_t wordAddress(const Surface& s, int x, int y);

struct ByteEdit { uint32_t addr; uint8_t before, after; };

// Un trait : chaque octet une fois, avec sa valeur avant le trait et la dernière posée.
// Un import peut changer la palette sans changer les plans. La fenêtre applique
// cette paire au même moment que les octets, sans ouvrir l'accès aux E/S du Bus.
struct PaletteEdit { std::array<uint16_t,16> before, after; };
struct Stroke {
    std::optional<PaletteEdit> palette;
    std::vector<ByteEdit> edits;
    void note(uint32_t addr, uint8_t before, uint8_t after);
    void refuse(uint32_t addr) { refused_.insert(addr); }
    std::size_t refused() const { return refused_.size(); }   // octets hors RAM, laissés tels quels
    void finish();                 // retire les octets revenus à leur valeur de départ
    bool empty() const { return edits.empty() && !palette; }
private:
    std::unordered_map<uint32_t, std::size_t> slot_;
    std::unordered_set<uint32_t> refused_;
};

struct Point { int x, y; };
// Bresenham, extrémités comprises.
std::vector<Point> linePoints(int x0, int y0, int x1, int y1);

struct Span { int left, right, y; };
// Rangées inclusives, limitées à [top, bottom], pour le dessin et son aperçu.
std::vector<Span> ellipseSpans(Point a, Point b, bool filled, int top, int bottom);

// Tuile transparente de 8 × 8 pixels, ancrée à l'origine de l'image.
struct Pattern {
    std::array<uint8_t, 8> rows;
    bool covers(int x, int y) const { return (rows[unsigned(y) & 7] & (0x80u >> (unsigned(x) & 7))) != 0; }
};
inline constexpr Pattern kSolidPattern{{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}};

// Copie indépendante de la RAM. Chaque case contient un index (ou un mot RGB565),
// ou -1 si le pixel source était illisible.
struct PixelBlock {
    int width = 0, height = 0;
    std::vector<int> pixels;
    bool empty() const { return pixels.empty(); }
};

// Dessin dans une surface. Tout est découpé aux bords ; chaque octet changé va dans `stroke`.
class Canvas {
public:
    Canvas(Memory& mem, const Surface& s, Stroke& stroke) : mem_(mem), s_(s), stroke_(stroke) {}
    // Index du pixel, -1 hors de l'image ou sur une mémoire illisible (trou).
    int  pixel(int x, int y) const;
    void setPixel(int x, int y, unsigned color);
    // Carré de `size` pixels de côté, centré sur (x, y) (le pixel en haut à gauche du
    // centre pour une taille paire).
    void brush(int x, int y, int size, unsigned color);
    void line(int x0, int y0, int x1, int y1, int size, unsigned color);
    void rect(int x0, int y0, int x1, int y1, bool filled, int size, unsigned color,
              const Pattern& pattern = kSolidPattern);
    void ellipse(Point a, Point b, bool filled, int size, unsigned color, const Pattern& pattern = kSolidPattern);
    PixelBlock copy(Point a, Point b) const;
    void paste(Point at, const PixelBlock& source);
    // Remplissage par diffusion (4 voisins), sans récursion : au plus une visite par
    // pixel de l'image. Renvoie le nombre de pixels peints.
    int  fill(int x, int y, unsigned color, const Pattern& pattern = kSolidPattern);
    const Surface& surface() const { return s_; }
private:
    Memory& mem_;
    Surface s_;
    Stroke& stroke_;
    void writeBits(uint32_t addr, uint8_t mask, uint8_t bits);
    void paintSpan(int left, int right, int y, unsigned color, const Pattern& pattern);
};

// Annuler et rétablir, par traits. Un octet n'est remis que s'il vaut encore ce que le
// trait y avait laissé : un octet changé depuis par la machine reste tel quel, compté
// dans `kept`. Bornée en octets notés et en traits : les plus anciens partent d'abord.
class History {
public:
    explicit History(std::size_t maxEdits = std::size_t(1) << 20, std::size_t maxStrokes = 256)
        : maxEdits_(maxEdits), maxStrokes_(maxStrokes) {}
    struct Result { int restored = 0, kept = 0; bool done = false; std::optional<PaletteEdit> palette; };
    void   push(Stroke&& s);              // efface ce qui pouvait se rétablir
    Result undo(Memory& mem);
    Result redo(Memory& mem);
    bool canUndo() const { return !done_.empty(); }
    bool canRedo() const { return !undone_.empty(); }
    std::size_t undoCount() const { return done_.size(); }
    std::size_t redoCount() const { return undone_.size(); }
    std::size_t edits() const { return edits_; }
    void clear() { done_.clear(); undone_.clear(); edits_ = 0; }
    // Défait un trait qui n'est pas (encore) dans l'historique : Échap pendant le tracé.
    static Result revert(Memory& mem, const Stroke& s);
private:
    std::deque<Stroke> done_;
    std::vector<Stroke> undone_;
    std::size_t edits_ = 0, maxEdits_, maxStrokes_;
    void trim();
};

// La machine vue par l'éditeur : lecture sans effet de bord (Bus::peekMapped8), écriture
// en RAM seulement (Bus::pokeRam8). Avant la première écriture réussie, les caches sont
// vidés comme après une écriture du pilote GEMDOS hôte (GemdosHd::flushCache) — et comme
// le fait le DMA disque sur Mega STE (Fdc : megaSteCacheFlushIfEnabled avant dmaWrite8) :
// le 68030 vide ses caches, le Mega STE son cache de 16 Ko. Le 68040 de Moira est
// cohérent sans cela (Cpu68k.cpp, caches du 68040 non modélisés). Un objet par lot.
class BusMemory : public Memory {
public:
    BusMemory(Bus& bus, Cpu68k* cpu) : bus_(bus), cpu_(cpu) {}
    bool read(uint32_t addr, uint8_t& v) const override;
    bool write(uint32_t addr, uint8_t v) override;
    bool flushed() const { return flushed_; }
private:
    Bus& bus_;
    Cpu68k* cpu_;
    bool flushed_ = false;
};

}  // namespace neost::paint
