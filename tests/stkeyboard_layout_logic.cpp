// Table de la fenêtre « Keyboard » (gui/StKeyboardLayout) contre les références.
// Le défaut du 2026-12-08 : la table suivait une image à huit touches de fonction
// libellées F1-F6, F9, F10 ; F7 ($41) et F8 ($42) n'y étaient pas, « \ » ($2B) et la
// touche ISO ($60) non plus, et rien ne lisait la table.
#include "gui/StKeyboardLayout.hpp"
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>

namespace {
using neost::stkbd::Key;

// [C] EmuTOS bios/keyb_us.h @ 65582fa6, keytbl_us_norm : caractère par scancode,
//     clavier américain sans Shift (0 = touche sans caractère).
const unsigned char kUsNorm[128] = {
       0, 0x1b,  '1',  '2',  '3',  '4',  '5',  '6',
     '7',  '8',  '9',  '0',  '-',  '=',    8, 0x09,
     'q',  'w',  'e',  'r',  't',  'y',  'u',  'i',
     'o',  'p',  '[',  ']', 0x0d,    0,  'a',  's',
     'd',  'f',  'g',  'h',  'j',  'k',  'l',  ';',
    '\'',  '`',    0, '\\',  'z',  'x',  'c',  'v',
     'b',  'n',  'm',  ',',  '.',  '/',    0,    0,
       0,  ' ',    0,    0,    0,    0,    0,    0,
       0,    0,    0,    0,    0,    0,    0,    0,
       0,    0,  '-',    0,    0,    0,  '+',    0,
       0,    0,    0, 0x7f,    0,    0,    0,    0,
       0,    0,    0,    0,    0,    0,    0,    0,
       0,    0,    0,  '(',  ')',  '/',  '*',  '7',
     '8',  '9',  '4',  '5',  '6',  '1',  '2',  '3',
     '0',  '.', 0x0d,    0,    0,    0,    0,    0,
       0,    0,    0,    0,    0,    0,    0,    0,
};

// [C] ROM du HD6301 de l'IKBD, ordre de balayage de la matrice (src/io/Ikbd.cpp,
//     kResetScanOrder) : les 95 touches du clavier, $60 comprise.
const unsigned char kMatrix[] = {
    0x1D, 0x3B, 0x2A, 0x3C, 0x38, 0x3D, 0x36, 0x3E, 0x01, 0x02, 0x0F, 0x10, 0x1E, 0x60,
    0x2C, 0x3F, 0x03, 0x04, 0x11, 0x12, 0x1F, 0x20, 0x2D, 0x40, 0x05, 0x06, 0x13, 0x14,
    0x21, 0x2E, 0x2F, 0x41, 0x07, 0x08, 0x15, 0x22, 0x23, 0x30, 0x31, 0x42, 0x09, 0x0A,
    0x16, 0x17, 0x24, 0x25, 0x32, 0x43, 0x0B, 0x0C, 0x18, 0x19, 0x26, 0x33, 0x39, 0x44,
    0x0D, 0x29, 0x1A, 0x1B, 0x27, 0x34, 0x3A, 0x62, 0x0E, 0x53, 0x52, 0x2B, 0x1C, 0x28,
    0x35, 0x61, 0x48, 0x47, 0x4B, 0x50, 0x4D, 0x6D, 0x70, 0x63, 0x64, 0x67, 0x68, 0x6A,
    0x6B, 0x6E, 0x71, 0x65, 0x66, 0x69, 0x4A, 0x6C, 0x4E, 0x6F, 0x72,
};

// [C] EmuTOS bios/ikbd.c @ 65582fa6, l. 50-92 ; [D] Hatari src/sdl/keymap.c @ 36a8acf0,
//     l. 220-255 : les touches sans caractère, par leur nom.
const struct { unsigned char sc; const char* name; } kNamed[] = {
    {0x3B, "F1"}, {0x3C, "F2"}, {0x3D, "F3"}, {0x3E, "F4"}, {0x3F, "F5"},
    {0x40, "F6"}, {0x41, "F7"}, {0x42, "F8"}, {0x43, "F9"}, {0x44, "F10"},
    {0x61, "Undo"}, {0x62, "Help"}, {0x52, "Insert"}, {0x47, "Clr/Home"}, {0x53, "Delete"},
    {0x48, "Up"}, {0x50, "Down"}, {0x4B, "Left"}, {0x4D, "Right"},
    {0x01, "Esc"}, {0x0E, "Backspace"}, {0x0F, "Tab"}, {0x1C, "Return"}, {0x39, "Space"},
    {0x72, "Enter (keypad)"}, {0x1D, "Control"}, {0x38, "Alternate"}, {0x3A, "Caps Lock"},
    {0x2A, "Shift (left)"}, {0x36, "Shift (right)"},
};

int g_count = 0, g_failures = 0;
void check(bool ok, const char* what, int sc) {
    ++g_count;
    if (ok) return;
    ++g_failures;
    std::fprintf(stderr, "[stkeyboard-layout] FAIL %s ($%02X)\n", what, sc);
}
} // namespace

int testStKeyboardLayout() {
    g_count = g_failures = 0;
    const Key* keys = neost::stkbd::keys();
    const int n = int(neost::stkbd::keyCount());

    // 1. Chaque touche de la matrice une fois et une seule, rien d'autre.
    int seen[256] = {0};
    for (int i = 0; i < n; ++i) ++seen[keys[i].sc];
    bool inMatrix[256] = {false};
    for (unsigned char sc : kMatrix) { inMatrix[sc] = true; check(seen[sc] == 1, "matrix key present exactly once", sc); }
    for (int sc = 0; sc < 256; ++sc) if (seen[sc] && !inMatrix[sc]) check(false, "scancode not in the IKBD matrix", sc);
    check(n == int(sizeof(kMatrix)), "key count equals the matrix size", n);

    // 2. Dix touches de fonction, seules dans leur rangée, dans l'ordre F1 … F10.
    int fn = 0, lastX = -1;
    for (int i = 0; i < n; ++i) {
        const Key& k = keys[i];
        if (k.row != 0) continue;
        char want[8];
        std::snprintf(want, sizeof want, "F%d", fn + 1);
        check(k.sc == 0x3B + fn, "function row: scancodes $3B-$44 in order", k.sc);
        check(std::strcmp(k.label, want) == 0, "function row: legend matches the scancode", k.sc);
        check(int(k.x) > lastX, "function row: left to right", k.sc);
        lastX = k.x;
        ++fn;
    }
    check(fn == 10, "ten function keys", fn);

    // 3. Noms et légendes.
    for (const auto& named : kNamed)
        for (int i = 0; i < n; ++i)
            if (keys[i].sc == named.sc) check(std::strcmp(keys[i].name, named.name) == 0, "named key", named.sc);
    for (int i = 0; i < n; ++i) {
        const Key& k = keys[i];
        const unsigned char c = k.sc < 128 ? kUsNorm[k.sc] : 0;
        if (c <= 0x20 || c == 0x7f) continue;                    // pas de caractère imprimable
        const char want[2] = {char(std::toupper(c)), 0};
        check(std::strcmp(k.label, want) == 0, "legend is the US character of the scancode", k.sc);
        check(k.name[0] == want[0], "name starts with that character", k.sc);
        // Le pavé se distingue du bloc principal dans l'infobulle.
        const bool keypad = k.sc == 0x4A || k.sc == 0x4E || (k.sc >= 0x63 && k.sc <= 0x71);
        check((std::strstr(k.name, "(keypad)") != nullptr) == keypad, "keypad keys say so", k.sc);
    }

    // 4. Géométrie : dans le cadre, sans recouvrement ; seuls les modificateurs collent.
    for (int i = 0; i < n; ++i) {
        const Key& a = keys[i];
        check(a.w > 0 && a.h > 0 && a.x + a.w <= neost::stkbd::kUnits
              && a.row + a.h <= neost::stkbd::kRows, "key inside the frame", a.sc);
        const bool modifier = a.sc == 0x2A || a.sc == 0x36 || a.sc == 0x1D || a.sc == 0x38;
        check(a.sticky == modifier, "sticky = Shift, Control, Alternate only", a.sc);
        for (int j = i + 1; j < n; ++j) {
            const Key& b = keys[j];
            const bool apart = a.x + a.w <= b.x || b.x + b.w <= a.x || a.row + a.h <= b.row || b.row + b.h <= a.row;
            check(apart, "keys do not overlap", a.sc);
        }
    }

    if (g_failures) std::fprintf(stderr, "[stkeyboard-layout] %d checks, %d FAIL\n", g_count, g_failures);
    else std::printf("[stkeyboard-layout] %d checks, 0 FAIL\n", g_count);
    return g_failures;
}
