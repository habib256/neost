// =============================================================================
//  EscpPrinter.cpp — cf. EscpPrinter.hpp (modèle, références, limites).
//
//  Les pages « C-nn » sont celles de [B] Epson, « ESC/P Reference Manual », éd. de
//  décembre 1997, colonne « 9-Pin ESC/P » (empreinte dans EscpPrinter.hpp). « FX-80 »
//  suivi d'une page renvoie au manuel de l'imprimante modélisée (référence au même endroit).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/EscpPrinter.hpp"

#include <cstring>

#include <algorithm>
#include <cmath>

namespace {
constexpr uint8_t ESC = 0x1B;

// Matrice 5 × 7 générique, par choix (cf. en-tête) : une colonne par octet, bit 0 = rangée du
// haut. Codes $20 à $7E.
constexpr uint8_t kFont[95][5] = {
    {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5F,0x00,0x00}, {0x00,0x07,0x00,0x07,0x00}, {0x14,0x7F,0x14,0x7F,0x14},
    {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62}, {0x36,0x49,0x55,0x22,0x50}, {0x00,0x05,0x03,0x00,0x00},
    {0x00,0x1C,0x22,0x41,0x00}, {0x00,0x41,0x22,0x1C,0x00}, {0x14,0x08,0x3E,0x08,0x14}, {0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08}, {0x00,0x60,0x60,0x00,0x00}, {0x20,0x10,0x08,0x04,0x02},
    {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00}, {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39}, {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}, {0x00,0x36,0x36,0x00,0x00}, {0x00,0x56,0x36,0x00,0x00},
    {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14}, {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06},
    {0x32,0x49,0x79,0x41,0x3E}, {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C}, {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01}, {0x3E,0x41,0x49,0x49,0x7A},
    {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00}, {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41},
    {0x7F,0x40,0x40,0x40,0x40}, {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46}, {0x46,0x49,0x49,0x49,0x31},
    {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F}, {0x1F,0x20,0x40,0x20,0x1F}, {0x3F,0x40,0x38,0x40,0x3F},
    {0x63,0x14,0x08,0x14,0x63}, {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}, {0x00,0x7F,0x41,0x41,0x00},
    {0x02,0x04,0x08,0x10,0x20}, {0x00,0x41,0x41,0x7F,0x00}, {0x04,0x02,0x01,0x02,0x04}, {0x40,0x40,0x40,0x40,0x40},
    {0x00,0x01,0x02,0x04,0x00}, {0x20,0x54,0x54,0x54,0x78}, {0x7F,0x48,0x44,0x44,0x38}, {0x38,0x44,0x44,0x44,0x20},
    {0x38,0x44,0x44,0x48,0x7F}, {0x38,0x54,0x54,0x54,0x18}, {0x08,0x7E,0x09,0x01,0x02}, {0x0C,0x52,0x52,0x52,0x3E},
    {0x7F,0x08,0x04,0x04,0x78}, {0x00,0x44,0x7D,0x40,0x00}, {0x20,0x40,0x44,0x3D,0x00}, {0x7F,0x10,0x28,0x44,0x00},
    {0x00,0x41,0x7F,0x40,0x00}, {0x7C,0x04,0x18,0x04,0x78}, {0x7C,0x08,0x04,0x04,0x78}, {0x38,0x44,0x44,0x44,0x38},
    {0x7C,0x14,0x14,0x14,0x08}, {0x08,0x14,0x14,0x18,0x7C}, {0x7C,0x08,0x04,0x04,0x08}, {0x48,0x54,0x54,0x54,0x20},
    {0x04,0x3F,0x44,0x40,0x20}, {0x3C,0x40,0x40,0x20,0x7C}, {0x1C,0x20,0x40,0x20,0x1C}, {0x3C,0x40,0x30,0x40,0x3C},
    {0x44,0x28,0x10,0x28,0x44}, {0x0C,0x50,0x50,0x50,0x3C}, {0x44,0x64,0x54,0x4C,0x44}, {0x00,0x08,0x36,0x41,0x00},
    {0x00,0x00,0x7F,0x00,0x00}, {0x00,0x41,0x36,0x08,0x00}, {0x10,0x08,0x08,0x10,0x08},
};

// Densités de ESC * sur une 9 aiguilles, en points par pouce : m = 0 à 7 (C-179).
constexpr int kDensity[8] = {60, 120, 120, 240, 80, 72, 90, 144};
// Pas vertical entre deux aiguilles : 1/72 de pouce (C-179 : densité verticale 72), soit
// trois cases de la trame.
constexpr int kPinPitch = EscpPrinter::kDpiY / 72;
}  // namespace

EscpPrinter::EscpPrinter() { powerOn(); }

const EscpModel* EscpPrinter::findModel(const char* key) {
    if (!key) return nullptr;
    for (const EscpModel& m : kEscpModels)
        if (!std::strcmp(m.key, key)) return &m;
    return nullptr;
}

bool EscpPrinter::setModel(const char* key) {
    const EscpModel* m = findModel(key);
    if (!m) return false;
    eject();
    model_ = m;
    endLine();
    page_.bands.assign(m->color ? page_.ink.size() : 0, 0);
    wait_ = Wait::None;
    dataLeft_ = 0;
    for (int i = 0; i < 4; ++i) reassign_[i] = i;
    initialize();
    ++revision_;
    return true;
}

// Couleur d'une case. Ruban noir : du blanc au noir selon l'encre. Ruban de couleur :
// mélange soustractif des bandes frappées (jaune + magenta = rouge, etc. ; C-194).
// [F] Teintes pleines et sans recouvrement partiel ; la bande noire l'emporte.
uint32_t EscpPrinter::Page::argb(std::size_t cell) const {
    const unsigned a = ink[cell];
    unsigned r = 0, g = 0, b = 0;
    const uint8_t band = bands.empty() ? uint8_t(kBlack) : bands[cell];
    if (!(band & kBlack)) {
        r = (band & kCyan) ? 0 : 255;
        g = (band & kMagenta) ? 0 : 255;
        b = (band & kYellow) ? 0 : 255;
    }
    r = 255 - a * (255 - r) / 255;
    g = 255 - a * (255 - g) / 255;
    b = 255 - a * (255 - b) / 255;
    return 0xFF000000u | r << 16 | g << 8 | b;
}

void EscpPrinter::powerOn() {
    page_.ink.assign(std::size_t(kPageW) * kPageH, 0);
    page_.bands.assign(model_->color ? page_.ink.size() : 0, 0);
    dirty_ = false;
    endLine();
    ejected_ = 0;
    bytes_ = 0;
    ++revision_;
    y_ = 0;
    wait_ = Wait::None;
    dataLeft_ = 0;
    for (int i = 0; i < 4; ++i) reassign_[i] = i;
    initialize();
}

// ESC @ (C-198) : réglages par défaut. La position de la tête sur la feuille et la feuille
// elle-même ne changent pas ; la ligne en cours repart de la marge.
void EscpPrinter::initialize() {
    lineSpacing_ = kDpiY / 6;              // ESC 2, 1/6 de pouce (C-53)
    pageLength_ = kPageH;
    leftMargin_ = 0;
    rightMargin_ = kPrintW;
    elite_ = condensed_ = wide_ = wideLine_ = false;
    bold_ = doubleStrike_ = italic_ = underline_ = false;
    script_ = 0;
    highPrintable_ = false;
    nlq_ = false;
    band_ = kBlack;
    extraSpace_ = 0;
    bottomMargin_ = 0;
    defaultTabs();
    endLine();
    x_ = 0;
}

void EscpPrinter::endLine() {
    journal_.clear();
    chars_.clear();
    dirtyBeforeLine_ = dirty_;
}

void EscpPrinter::rewindTo(std::size_t mark) {
    if (journal_.size() == mark) return;
    while (journal_.size() > mark) {
        const Touched& t = journal_.back();
        page_.ink[t.cell] = t.ink;
        if (!page_.bands.empty()) page_.bands[t.cell] = t.band;
        journal_.pop_back();
    }
    if (journal_.empty()) dirty_ = dirtyBeforeLine_;
    ++revision_;
}

// Taquets par défaut : toutes les huit colonnes (C-62), comptées à 10 cpi.
void EscpPrinter::defaultTabs() {
    tabs_.clear();
    for (int col = 8; col * 24 < kPrintW; col += 8) tabs_.push_back(col * 24);
}

// ESC D n1 … nk NUL (C-62) : taquets aux colonnes n, au pas du moment, depuis la marge
// gauche. Une valeur plus petite que la précédente clôt la liste, comme NUL ; 32 au plus.
// Changer de pas ensuite ne les déplace pas : ils sont gardés en cases.
void EscpPrinter::setTabs() {
    tabs_.clear();
    const double pitch = charAdvance();
    int previous = 0;
    for (uint8_t n : args_) {
        if (n == 0 || n <= previous || tabs_.size() >= 32) break;
        tabs_.push_back(int(n * pitch));
        previous = n;
    }
}

// HT (C-43) : au taquet suivant ; sans taquet avant la marge droite, la commande est
// ignorée (C-62).
void EscpPrinter::horizontalTab() {
    for (int t : tabs_) {
        if (leftMargin_ + t > x_ + 0.5) {
            if (leftMargin_ + t <= rightMargin_) { x_ = leftMargin_ + t; chars_.clear(); }
            return;
        }
    }
}

// Avance d'un caractère, en cases de 1/240 de pouce : 10 cpi (ESC P, C-101), 12 cpi
// (ESC M, C-103), condensé (SI, C-134 : 17,14 cpi depuis 10, 20 depuis 12), largeur double
// (SO, ESC W ; C-140, C-146). [B] Manuel FX-80, p. PDF 76 (59) : sur cette imprimante l'élite
// masque le condensé, « which has a higher priority ».
double EscpPrinter::charAdvance() const {
    double a = elite_ ? 20.0 : 24.0;
    if (condensed_ && !(elite_ && model_->fx80Manual)) a = elite_ ? 12.0 : 14.0;
    a += extraSpace_;                      // ESC SP (C-109), doublé en largeur double
    if (wide_ || wideLine_) a *= 2;
    return a;
}

void EscpPrinter::dot(double x, int y) {
    // Un pâté de 3 × 3 cases, plus dense au centre (cf. en-tête).
    static constexpr uint8_t kBlob[3][3] = {{110, 215, 110}, {215, 255, 215}, {110, 215, 110}};
    const int cx = kLeftEdge + int(std::lround(x)), cy = y;
    if (journal_.size() + 9 > kJournalMax) endLine();
    for (int dy = -1; dy <= 1; ++dy) {
        const int py = cy + dy;
        if (py < 0 || py >= kPageH) continue;
        for (int dx = -1; dx <= 1; ++dx) {
            const int px = cx + dx;
            if (px < 0 || px >= kPageW) continue;
            const std::size_t at = std::size_t(py) * kPageW + std::size_t(px);
            uint8_t& cell = page_.ink[at];
            journal_.push_back({uint32_t(at), cell, page_.bands.empty() ? uint8_t(0) : page_.bands[at]});
            cell = uint8_t(std::min(255, int(cell) + kBlob[dy + 1][dx + 1]));
            if (!page_.bands.empty()) page_.bands[at] |= band_;
        }
    }
    dirty_ = true;
    ++revision_;
}

void EscpPrinter::newPage() {
    if (dirty_) {
        ++ejected_;
        if (sink_) sink_(page_, ejected_);
        std::fill(page_.ink.begin(), page_.ink.end(), uint8_t(0));
        std::fill(page_.bands.begin(), page_.bands.end(), uint8_t(0));
        dirty_ = false;
        ++revision_;
    }
    endLine();
    y_ = 0;
}

void EscpPrinter::eject() {
    newPage();
    x_ = leftMargin_;
}

// LF (C-27), ESC J (C-41) : avance verticale. Passé le bas de la feuille, la suivante
// arrive (C-42).
void EscpPrinter::lineFeed(int units) {
    endLine();
    y_ += units;
    wideLine_ = false;                     // SO ne vaut que pour la ligne (C-140)
    if (y_ < 0) y_ = 0;
    // Marge du bas (ESC N, C-18) : les n dernières lignes de la page sont sautées.
    if (y_ + 9 * kPinPitch > pageLength_ - bottomMargin_) newPage();
}

void EscpPrinter::carriageReturn() {       // CR (C-25)
    endLine();
    x_ = leftMargin_;
}

void EscpPrinter::printChar(uint8_t c) {
    const double advance = charAdvance();
    // [B] FX-80, p. PDF 59 (42), table 2-3 : les codes 160 à 254 sont le jeu italique, 32 à
    // 126 le jeu romain ; 128 à 159 et 255 répètent les codes de commande 0 à 31 et 127 (put).
    // Rendus imprimables par ESC 6, ces derniers sont des lettres internationales italiques
    // (p. PDF 226, 209), dessinées p. 243-247 du manuel de 1983 (cf. en-tête). La matrice
    // générique ne les a pas : une case blanche.
    const bool italic = italic_ || c >= 0xA0;
    const uint8_t ch = (c & 0x7F) < 0x20 || (c & 0x7F) > 0x7E ? 0x20 : c & 0x7F;
    if (x_ + advance > rightMargin_ + 0.5) {       // fin de ligne : retour et saut (C-21)
        carriageReturn();
        lineFeed(lineSpacing_);
    }
    beginChar();
    // [B] Manuel FX-80, p. PDF 80 (63) : le gras n'existe qu'en pica, « can never be combined
    // with either the Elite or the Compressed Mode » ; p. PDF 89 (72) : exposant et indice
    // sortent toujours en double frappe.
    const bool fx80 = model_->fx80Manual;
    const bool bold = bold_ && !(fx80 && (elite_ || condensed_));
    const bool twice = doubleStrike_ || (fx80 && script_ != 0);
    const uint8_t* glyph = kFont[ch - 0x20];
    // Cinq colonnes et un blanc ; l'espace de ESC SP s'ajoute après le caractère.
    const double column = (advance - extraSpace_ * ((wide_ || wideLine_) ? 2 : 1)) / 6.0;
    const int passes = (wide_ || wideLine_) ? 2 : 1;
    for (int col = 0; col < 5; ++col) {
        for (int row = 0; row < 7; ++row) {
            if (!(glyph[col] >> row & 1)) continue;
            // Exposant et indice (ESC S, C-129) : caractère écrasé aux deux tiers, en haut
            // ou en bas de la ligne. Le manuel FX-80, p. PDF 88 (71), dit « about half ».
            // [F] Forme exacte non relevée.
            const int py = script_ == 0 ? y_ + row * kPinPitch
                         : script_ == 1 ? y_ + row * 2
                                        : y_ + 4 * kPinPitch + row * 2;
            const double slant = italic ? (6 - row) * 0.5 : 0.0;
            for (int pass = 0; pass < passes; ++pass) {
                const double px = x_ + col * column + pass * column / 2 + slant;
                dot(px, py);
                // Gras (ESC E, C-110) : chaque point répété un demi-pas plus loin.
                if (bold) dot(px + 2, py);
                // Double frappe (ESC G, C-121) : second passage décalé de 1/216 de pouce,
                // soit un tiers de point ([B] FX-80, p. PDF 89, 72).
                // Pas de double frappe en qualité courrier (C-94).
                if (twice && !nlq_) dot(px, py + 1);
                // Qualité courrier (ESC x) : second passage 1/216 de pouce plus bas (cf. en-tête).
                if (nlq_) dot(px + 1, py + 1);
            }
        }
    }
    // ESC - (C-125) : neuvième aiguille. [B] Manuel FX-80, p. PDF 88 (71) : l'FX-80 avance le
    // papier d'une rangée et souligne sous le dernier point possible d'un caractère.
    if (underline_)
        for (double px = x_; px < x_ + advance; px += 2) dot(px, y_ + (fx80 ? 9 : 8) * kPinPitch);
    x_ += advance;
}

// Colonne d'image : bit 7 = aiguille du haut (C-177). `ninth` : neuvième aiguille de ESC ^.
void EscpPrinter::graphicsColumn(uint8_t top, bool ninth) {
    chars_.clear();                                 // DEL n'ôte que des caractères (C-202)
    if (x_ < rightMargin_ + 0.5) {                  // au-delà de la marge : ignoré (C-191)
        for (int pin = 0; pin < 8; ++pin)
            if (top & (0x80 >> pin)) dot(x_, y_ + pin * kPinPitch);
        if (ninth) dot(x_, y_ + 8 * kPinPitch);
    }
    x_ += dataStep_;
}

void EscpPrinter::beginGraphics(int dpi, unsigned columns, bool ninePin) {
    dataStep_ = double(kDpiX) / dpi;
    dataNinePin_ = ninePin;
    dataSecond_ = false;
    dataLeft_ = columns * (ninePin ? 2u : 1u);
    wait_ = dataLeft_ ? Wait::Data : Wait::None;
}

void EscpPrinter::control(uint8_t c) {
    switch (c) {
    case 0x08: chars_.clear(); x_ = std::max<double>(leftMargin_, x_ - charAdvance()); break;      // BS (C-48)
    case 0x09: horizontalTab(); break;                                             // HT (C-43)
    case 0x0A: lineFeed(lineSpacing_); break;                                      // LF (C-27)
    case 0x0B: lineFeed(lineSpacing_); break;       // VT sans taquets : un saut de ligne (C-45)
    case 0x0C: newPage(); carriageReturn(); break;                                 // FF (C-29)
    case 0x0D: carriageReturn(); break;                                            // CR (C-25)
    case 0x0E: wideLine_ = true; break;                                            // SO (C-140)
    case 0x0F: condensed_ = true; break;                                           // SI (C-134)
    case 0x12: condensed_ = false; break;                                          // DC2 (C-138)
    case 0x14: wideLine_ = false; break;                                           // DC4 (C-144)
    // [B] Manuel FX-80, p. PDF 63 (46) : DEL ôte le dernier caractère du tampon, CAN tout son
    // texte ; ni l'un ni l'autre ne touche aux réglages. ESC/P 1997 : CAN ôte aussi les images et
    // ramène la tête à la marge gauche (C-200) ; DEL est sans effet après ESC $, ESC \ ou HT
    // (C-202).
    case 0x18: rewindTo(0); chars_.clear(); x_ = leftMargin_; break;
    case 0x7F:
        if (!chars_.empty()) {
            rewindTo(chars_.back().mark);
            x_ = chars_.back().x;
            chars_.pop_back();
        }
        break;
    case ESC: wait_ = Wait::Esc; break;
    default: break;                                 // BEL, DC1, DC3, NUL : sans effet ici
    }
}

void EscpPrinter::escape(uint8_t c) {
    wait_ = Wait::None;
    command_ = c;
    // Commande absente de ce modèle (io/EscpModels.hpp) : perdue, paramètres compris.
    if (!model_->hasEsc(c)) return;
    switch (c) {
    case '@': initialize(); break;                                                 // C-198
    case '0': lineSpacing_ = kDpiY / 8; break;                                     // C-51
    case '1': lineSpacing_ = 7 * kDpiY / 72; break;                                // C-60
    case '2': lineSpacing_ = kDpiY / 6; break;                                     // C-53
    case '4': italic_ = true; break;                                               // C-114
    case '5': italic_ = false; break;                                              // C-116
    case 'E': bold_ = true; break;                                                 // C-110
    case 'F': bold_ = false; break;                                                // C-112
    case 'G': doubleStrike_ = true; break;                                         // C-121
    case 'H': doubleStrike_ = false; break;                                        // C-123
    case 'M': elite_ = true; break;                                                // C-103
    case 'P': elite_ = false; break;                                               // C-101
    case 'T': script_ = 0; break;                                                  // C-131
    case 'O': bottomMargin_ = 0; break;                                            // C-20
    case 0x0E: wideLine_ = true; break;             // ESC SO (C-142)
    case 0x0F: condensed_ = true; break;            // ESC SI (C-136)
    // ESC 6 rend imprimables $80-$9F et $FF, ESC 7 en refait des commandes ([B] manuel FX-80,
    // p. PDF 225-226, 208-209). ESC/P 1997, C-152 : sans effet quand la table italique est
    // choisie, la seule servie ici pour les autres modèles.
    case '6': highPrintable_ = model_->fx80Manual; break;
    case '7': highPrintable_ = false; break;
    case '8': case '9': case '<': case '=': case '>': case '#':
        break;                                      // sans paramètre, sans effet sur la feuille
    // Un octet de paramètre.
    case '3': case 'A': case 'J': case 'j': case '-': case 'W': case 'S': case '!':
    case 'C': case 'N': case 'Q': case 'l': case 'R': case 'U': case 's': case 'x':
    case 'k': case 'p': case ' ': case 'a': case 't': case 'I': case 'm': case 'i':
    case 0x19: case '/': case 'w': case 'g': case 'r':
        need(1);
        break;
    // [B] Manuel FX-80, p. PDF 222 (205) : ESC % n1 n2, n2 = zone de RAM ; un seul octet dans
    // l'ESC/P de 1997 (C-92).
    case '%':
        need(model_->fx80Manual ? 2 : 1);
        break;
    // Deux octets.
    case '$': case '\\': case 'K': case 'L': case 'Y': case 'Z': case '?': case 'e': case 'f':
        need(2);
        break;
    // Trois octets.
    case '*': case '^': case '&': case ':': case '(':
        need(3);
        break;
    // Listes closes par NUL (taquets) : consommées.
    case 'D': case 'B': case 'b':
        need(0);
        wait_ = Wait::Args;
        break;
    default: break;                                 // commande inconnue : l'octet est perdu
    }
}

void EscpPrinter::finishArgs() {
    wait_ = Wait::None;
    const uint8_t a = args_.empty() ? 0 : args_[0];
    const unsigned word = args_.size() >= 2 ? unsigned(args_[0]) | unsigned(args_[1]) << 8 : 0;
    switch (command_) {
    case '3': lineSpacing_ = a; break;                          // n/216 (C-56)
    case 'A': lineSpacing_ = a * kPinPitch; break;              // n/72 (C-59)
    case 'J': lineFeed(a); break;                               // n/216 (C-41)
    case 'j': lineFeed(-int(a)); break;                         // recul de n/216 (C-214)
    case '-': underline_ = (a & 1) != 0; break;                 // C-125
    case 'W': wide_ = (a & 1) != 0; break;                      // C-146
    case 'S': script_ = (a & 1) ? 2 : 1; break;                 // 0 exposant, 1 indice (C-129)
    case 'x': nlq_ = model_->nlq && (a & 1) != 0; break;        // 0/48 brouillon, 1/49 courrier (C-94)
    case ' ': if (a <= 127) extraSpace_ = a * 2; break;         // n/120 de pouce (C-109)
    case 'r':                                                   // couleur du ruban (C-194)
        if (model_->color && a <= 6) {
            static constexpr uint8_t kBands[7] = {kBlack, kMagenta, kCyan, kMagenta | kCyan,
                                                  kYellow, kYellow | kMagenta, kYellow | kCyan};
            band_ = kBands[a];
        }
        break;
    case 'N':                                                   // marge du bas, en lignes (C-18)
        if (a >= 1 && a <= 127 && a * lineSpacing_ < pageLength_) bottomMargin_ = a * lineSpacing_;
        break;
    case 'f':                                                   // ESC f m n (C-47)
        if (args_[1] > 127) break;
        if (a == 0) {                                           // n espaces au pas du moment
            chars_.clear();
            x_ = std::min<double>(rightMargin_, x_ + args_[1] * charAdvance());
        } else if (a == 1) {                                    // n sauts de ligne, puis la marge
            for (unsigned i = 0; i < args_[1]; ++i) lineFeed(lineSpacing_);
            carriageReturn();
        }
        break;
    case 'e':
        // ESC e m n (C-69) : taquets à intervalle fixe. La page se contredit sur m. [B] Epson,
        // LX-800 User's Manual (1987), p. A-17 (p. PDF 93) : 0 = horizontal, au pas courant (21 en pica,
        // 25 en élite, 36 en condensé au plus) ; 1 = vertical, non tenu ici. [B] Sur la RX-80, taquets en
        // pica « regardless of the current pitch » (manuel FX-100, 1983, p. 293, p. PDF 48).
        if (a == 0 && args_[1] >= 1) {
            tabs_.clear();
            const int step = int(args_[1] * (std::strcmp(model_->key, "rx80") == 0 ? 24.0 : charAdvance()));
            for (int t = step; t < kPrintW && tabs_.size() < 32; t += step) tabs_.push_back(t);
        }
        break;
    case '!':                                                   // sélection groupée (C-118)
        // [B] Manuel FX-80, p. PDF 90 (73) et table 5-1, p. PDF 93 (76) : seuls la largeur et
        // le poids sont choisis, « 16 unique combinations » ; « @ » (64) y est le pica simple,
        // sans italique. Les bits 6 et 7 ne valent que pour l'ESC/P de 1997.
        elite_ = a & 0x01;
        condensed_ = a & 0x04;
        bold_ = a & 0x08;
        doubleStrike_ = a & 0x10;
        wide_ = a & 0x20;
        if (model_->fx80Manual) break;
        italic_ = a & 0x40;
        underline_ = a & 0x80;
        break;
    case 'C':                                                   // longueur de page (C-13, C-15)
        if (a == 0) { need(1); command_ = 0xC0; return; }       // ESC C NUL n : en pouces
        if (a <= 127) { pageLength_ = std::min(kPageH, a * lineSpacing_); bottomMargin_ = 0; }
        break;
    case 0xC0:
        if (a >= 1 && a <= 22) { pageLength_ = std::min(kPageH, a * kDpiY); bottomMargin_ = 0; }
        break;
    case 'Q':                                                   // marge droite, en colonnes (C-21)
        if (a * charAdvance() > leftMargin_) rightMargin_ = std::min<int>(kPrintW, int(a * charAdvance()));
        break;
    case 'l':                                                   // marge gauche, en colonnes (C-23)
        if (a * charAdvance() < rightMargin_) { leftMargin_ = int(a * charAdvance()); x_ = std::max<double>(x_, leftMargin_); }
        break;
    case '$': chars_.clear(); x_ = std::min<double>(rightMargin_, leftMargin_ + word * 4.0); break;   // × 1/60 (C-31)
    case '\\': {                                                // relatif, × 1/120, signé (C-33, C-34)
        const int rel = int(int16_t(uint16_t(word)));
        chars_.clear();
        x_ = std::clamp<double>(x_ + rel * 2.0, leftMargin_, rightMargin_);
        break;
    }
    case 'K': case 'L': case 'Y': case 'Z': {                   // C-183 à C-189, réassignés par ESC ?
        const int which = command_ == 'K' ? 0 : command_ == 'L' ? 1 : command_ == 'Y' ? 2 : 3;
        beginGraphics(kDensity[reassign_[which]], word & 0x1FFF, false);
        break;
    }
    case '?': {                                                 // ESC ? s n (C-181)
        const int which = a == 'K' ? 0 : a == 'L' ? 1 : a == 'Y' ? 2 : a == 'Z' ? 3 : -1;
        if (which >= 0 && args_[1] <= 7) reassign_[which] = args_[1];
        break;
    }
    case '*': {                                                 // ESC * m nL nH (C-179)
        const unsigned columns = (unsigned(args_[1]) | unsigned(args_[2]) << 8) & 0x1FFF;
        // Densité inconnue : les colonnes annoncées sont tout de même consommées, sans
        // quoi les octets d'image seraient imprimés comme du texte.
        // Il en va de même d'une densité que ce modèle n'a pas (m = 7 hors EX-800).
        const bool known = a <= 7 && (model_->densities >> a & 1);
        beginGraphics(kDensity[known ? a : 0], columns, false);
        if (!known) dataStep_ = -1;                             // données à jeter
        break;
    }
    case '^': {                                                 // 9 aiguilles, deux octets par colonne (C-191)
        const unsigned columns = (unsigned(args_[1]) | unsigned(args_[2]) << 8) & 0x1FFF;
        beginGraphics(a == 1 ? 120 : 60, columns, true);
        break;
    }
    case '&': {
        // Caractères définis par l'utilisateur (C-86) : non servis, mais leurs données
        // sont consommées. [B] FX-80, p. PDF 222 (205) et 229 (212) : douze octets par
        // caractère, un attribut puis onze colonnes.
        const unsigned first = args_[1], last = args_[2];
        dataLeft_ = last >= first ? (last - first + 1) * 12u : 0;
        dataStep_ = -1;                                         // repère : données à jeter
        wait_ = dataLeft_ ? Wait::Data : Wait::None;
        break;
    }
    case '(':                                                   // ESC ( c nL nH : données à jeter
        dataLeft_ = (unsigned(args_[1]) | unsigned(args_[2]) << 8) & 0x7FFF;
        dataStep_ = -1;
        wait_ = dataLeft_ ? Wait::Data : Wait::None;
        break;
    case 'D': case 'B': case 'b':                               // listes de taquets : ignorées
    default:
        break;                                                  // paramètre consommé, sans effet
    }
}

void EscpPrinter::put(uint8_t byte) {
    ++bytes_;
    switch (wait_) {
    case Wait::Data:
        if (dataStep_ < 0) {
            // données d'une commande non servie
        } else if (dataNinePin_) {
            if (!dataSecond_) dataTop_ = byte;
            else graphicsColumn(dataTop_, (byte & 1) != 0);
            dataSecond_ = !dataSecond_;
        } else {
            graphicsColumn(byte, false);
        }
        if (--dataLeft_ == 0) wait_ = Wait::None;
        return;
    case Wait::Esc:
        escape(byte);
        return;
    case Wait::Args:
        if (command_ == 'D' || command_ == 'B' || command_ == 'b') {
            // Liste close par NUL, 32 taquets au plus (C-61) : au-delà, on rend la main.
            args_.push_back(byte);
            if (byte == 0 || args_.size() > 64) {
                wait_ = Wait::None;
                if (command_ == 'D') setTabs();
            }
            return;
        }
        args_.push_back(byte);
        if (args_.size() >= argNeed_) finishArgs();
        return;
    case Wait::None:
        break;
    }
    // Codes de commande hauts : $80-$9F (C-153) et $FF, soit DEL ([B] manuel FX-80, table 2-3,
    // p. PDF 59, 42).
    const bool high = (byte >= 0x80 && byte < 0xA0) || byte == 0xFF;
    if (byte < 0x20 || byte == 0x7F) control(byte);
    else if (high && !highPrintable_) control(byte & 0x7F);
    else printChar(byte);
}