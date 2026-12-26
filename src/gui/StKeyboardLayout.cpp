// =============================================================================
//  StKeyboardLayout.cpp — cf. StKeyboardLayout.hpp.
//
//  Scancodes :
//  [B] Atari, Intelligent Keyboard (ikbd) Protocol, 26 février 1985, annexe A p. 19-21 (sha256 7259088e) : codes
//      $01 à $72, $60 compris (touche ISO).
//  [C] EmuTOS bios/ikbd.c @ 65582fa6, l. 50-92 : KEY_F1 $3B … KEY_F10 $44,
//      KEY_UNDO $61, KEY_HELP $62, KEY_INSERT $52, KEY_HOME $47, KEY_DELETE $53,
//      flèches haut $48, gauche $4B, droite $4D, bas $50, KEY_ENTER $72,
//      pavé 7 8 9 4 5 6 1 2 3 0 = $67-$70, Shift $2A/$36, Control $1D,
//      Alternate $38, Caps Lock $3A.
//  [C] EmuTOS bios/keyb_us.h @ 65582fa6, keytbl_us_norm : le caractère de chaque
//      touche imprimable, indexé par scancode ($4A « - » et $4E « + » du pavé,
//      $63 « ( », $64 « ) », $65 « / », $66 « * », $71 « . », $2B « \ », $29 « ` »).
//      Les légendes ci-dessous sont celles de cette table ; le test les y confronte.
//  [D] Hatari src/sdl/keymap.c @ 36a8acf0 (v2.6.1-670), l. 200-255 : mêmes valeurs.
//  [C] Ordre de balayage de la ROM du HD6301 (src/io/Ikbd.cpp, kResetScanOrder) :
//      les 95 scancodes de la matrice, $60 compris ; la table en porte exactement
//      le même ensemble.
//
//  Géométrie : celle du clavier virtuel du cœur libretro (src/libretro/Osk.cpp),
//  en quarts de touche.
//  [B] Ordre et position des touches : dessin du clavier américain, Mega STE Owner's Manual rév. B (1991), PDF
//      p. 16 (p. 2-8), sha256 85eceba6. Le clavier du 520/1040 ST n'y figure pas.
//  [F] Largeurs approchées. Mesurées sur ce dessin, en touches : espace 8,5 (ici 10), Shift droit 1,6 (3,25),
//      Alternate 1,8 (1,5), F1-F10 1,55 (1,25) ; Return y couvre deux rangées, une ici. Tranché par : une photo cotée
//      du clavier du 520/1040 ST (TODO.md, « Clavier virtuel : géométrie cotée et légendes »).
//  La touche $60 (à gauche de Z) n'existe que sur les claviers non américains
//  ([C] absente de keytbl_us_norm, présente des tables UK, DE, FR, ES — relevé de
//  src/libretro/Osk.cpp). Elle est toujours proposée : le TOS chargé décide de ce
//  qu'elle tape.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "gui/StKeyboardLayout.hpp"

namespace neost::stkbd {
namespace {

constexpr Key kKeys[] = {
    // Rangée des fonctions : DIX touches
    {0x3B, 6,0,5,1,false,"F1","F1"}, {0x3C,11,0,5,1,false,"F2","F2"}, {0x3D,16,0,5,1,false,"F3","F3"},
    {0x3E,21,0,5,1,false,"F4","F4"}, {0x3F,26,0,5,1,false,"F5","F5"}, {0x40,31,0,5,1,false,"F6","F6"},
    {0x41,36,0,5,1,false,"F7","F7"}, {0x42,41,0,5,1,false,"F8","F8"}, {0x43,46,0,5,1,false,"F9","F9"},
    {0x44,51,0,5,1,false,"F10","F10"},
    // Rangée 1 : Esc 1 … = ` Backspace | Help Undo | ( ) / *
    {0x01, 0,1,4,1,false,"Esc","Esc"},
    {0x02, 4,1,4,1,false,"1","1"}, {0x03, 8,1,4,1,false,"2","2"}, {0x04,12,1,4,1,false,"3","3"},
    {0x05,16,1,4,1,false,"4","4"}, {0x06,20,1,4,1,false,"5","5"}, {0x07,24,1,4,1,false,"6","6"},
    {0x08,28,1,4,1,false,"7","7"}, {0x09,32,1,4,1,false,"8","8"}, {0x0A,36,1,4,1,false,"9","9"},
    {0x0B,40,1,4,1,false,"0","0"}, {0x0C,44,1,4,1,false,"-","-"}, {0x0D,48,1,4,1,false,"=","="},
    {0x29,52,1,4,1,false,"`","`"}, {0x0E,56,1,6,1,false,"Bksp","Backspace"},
    {0x62,64,1,6,1,false,"Help","Help"}, {0x61,70,1,6,1,false,"Undo","Undo"},
    {0x63,78,1,4,1,false,"(","( (keypad)"}, {0x64,82,1,4,1,false,")",") (keypad)"},
    {0x65,86,1,4,1,false,"/","/ (keypad)"}, {0x66,90,1,4,1,false,"*","* (keypad)"},
    // Rangée 2 : Tab Q … ] Delete | Insert ↑ Clr/Home | 7 8 9 -
    {0x0F, 0,2,6,1,false,"Tab","Tab"},
    {0x10, 6,2,4,1,false,"Q","Q"}, {0x11,10,2,4,1,false,"W","W"}, {0x12,14,2,4,1,false,"E","E"},
    {0x13,18,2,4,1,false,"R","R"}, {0x14,22,2,4,1,false,"T","T"}, {0x15,26,2,4,1,false,"Y","Y"},
    {0x16,30,2,4,1,false,"U","U"}, {0x17,34,2,4,1,false,"I","I"}, {0x18,38,2,4,1,false,"O","O"},
    {0x19,42,2,4,1,false,"P","P"}, {0x1A,46,2,4,1,false,"[","["}, {0x1B,50,2,4,1,false,"]","]"},
    {0x53,54,2,8,1,false,"Delete","Delete"},
    {0x52,64,2,4,1,false,"Ins","Insert"}, {0x48,68,2,4,1,false,"Up","Up"}, {0x47,72,2,4,1,false,"Clr","Clr/Home"},
    {0x67,78,2,4,1,false,"7","7 (keypad)"}, {0x68,82,2,4,1,false,"8","8 (keypad)"},
    {0x69,86,2,4,1,false,"9","9 (keypad)"}, {0x4A,90,2,4,1,false,"-","- (keypad)"},
    // Rangée 3 : Control A … ' Return \ | ← ↓ → | 4 5 6 +
    {0x1D, 0,3,7,1,true,"Control","Control"},
    {0x1E, 7,3,4,1,false,"A","A"}, {0x1F,11,3,4,1,false,"S","S"}, {0x20,15,3,4,1,false,"D","D"},
    {0x21,19,3,4,1,false,"F","F"}, {0x22,23,3,4,1,false,"G","G"}, {0x23,27,3,4,1,false,"H","H"},
    {0x24,31,3,4,1,false,"J","J"}, {0x25,35,3,4,1,false,"K","K"}, {0x26,39,3,4,1,false,"L","L"},
    {0x27,43,3,4,1,false,";",";"}, {0x28,47,3,4,1,false,"'","'"},
    {0x1C,51,3,7,1,false,"Return","Return"}, {0x2B,58,3,4,1,false,"\\","\\"},
    {0x4B,64,3,4,1,false,"Left","Left"}, {0x50,68,3,4,1,false,"Down","Down"}, {0x4D,72,3,4,1,false,"Right","Right"},
    {0x6A,78,3,4,1,false,"4","4 (keypad)"}, {0x6B,82,3,4,1,false,"5","5 (keypad)"},
    {0x6C,86,3,4,1,false,"6","6 (keypad)"}, {0x4E,90,3,4,1,false,"+","+ (keypad)"},
    // Rangée 4 : Shift, touche ISO $60, Z … / Shift | 1 2 3 Enter
    {0x2A, 0,4,5,1,true,"Shift","Shift (left)"}, {0x60, 5,4,4,1,false,"<","ISO key (not on US keyboards)"},
    {0x2C, 9,4,4,1,false,"Z","Z"}, {0x2D,13,4,4,1,false,"X","X"}, {0x2E,17,4,4,1,false,"C","C"},
    {0x2F,21,4,4,1,false,"V","V"}, {0x30,25,4,4,1,false,"B","B"}, {0x31,29,4,4,1,false,"N","N"},
    {0x32,33,4,4,1,false,"M","M"}, {0x33,37,4,4,1,false,",",","}, {0x34,41,4,4,1,false,".","."},
    {0x35,45,4,4,1,false,"/","/"}, {0x36,49,4,13,1,true,"Shift","Shift (right)"},
    {0x6D,78,4,4,1,false,"1","1 (keypad)"}, {0x6E,82,4,4,1,false,"2","2 (keypad)"},
    {0x6F,86,4,4,1,false,"3","3 (keypad)"}, {0x72,90,4,4,2,false,"Ent","Enter (keypad)"},
    // Rangée 5 : Alternate Espace Caps Lock | 0 .
    {0x38, 4,5,6,1,true,"Alt","Alternate"}, {0x39,10,5,40,1,false,"","Space"},
    {0x3A,50,5,6,1,false,"Caps","Caps Lock"},   // bascule au make côté TOS : touche momentanée
    {0x70,78,5,8,1,false,"0","0 (keypad)"}, {0x71,86,5,4,1,false,".",". (keypad)"},
};

} // namespace

const Key* keys() { return kKeys; }
std::size_t keyCount() { return sizeof(kKeys) / sizeof(kKeys[0]); }

} // namespace neost::stkbd
