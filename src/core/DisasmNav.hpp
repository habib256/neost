// =============================================================================
//  DisasmNav.hpp — se déplacer dans un listing 68000/68030 : vers le bas, ce qui est
//  trivial (l'adresse plus la longueur), et vers le HAUT, ce qui ne l'est pas.
//
//  Une instruction du 68000 fait de 2 à 10 octets (MOVE.L abs.L,abs.L), une du 68030
//  jusqu'à 22 (adressage indirect mémoire avec ses extensions) ; un mot pris au hasard
//  est souvent un début d'instruction plausible. Remonter d'une ligne, c'est donc
//  retrouver le début de l'instruction qui FINIT pile sur la ligne d'ancrage :
//
//    1. depuis un début CONNU (le PC, un arrêt passé, une ligne déjà affichée, un
//       symbole), la suite des instructions décodées doit retomber exactement sur
//       l'ancre : la dernière avant elle est la réponse ;
//    2. sinon, chaque mot pair d'une fenêtre en arrière sert de départ : les suites
//       valides qui retombent sur l'ancre votent pour leur dernière instruction (le
//       code du 68000 se resynchronise vite, les départs faux convergent) ;
//    3. sinon, on remonte d'UN MOT, montré comme une donnée (`dc.w`) quand une
//       instruction plus longue y commence, pour que la ligne s'enchaîne quand même.
//       Ces lignes sont incertaines. Depuis une ligne incertaine (on est dans une table
//       ou une chaîne), une voix isolée ne suffit plus : il en faut deux pour ressortir de
//       la donnée, sinon on continue mot à mot jusqu'à la fin du code au-dessus.
//
//  Une ligne obtenue ainsi s'enchaîne TOUJOURS sur la suivante : son adresse plus sa
//  longueur donne la ligne d'en dessous, et redescendre retrace les mêmes lignes. Une
//  erreur reste possible PLUS HAUT, là où rien n'ancre le décodage (données mêlées au
//  code) ; le PC, les arrêts passés et les lignes déjà vues l'évitent autour du code
//  qui tourne.
//
//  Pour remonter, une instruction doit aussi être VRAISEMBLABLE : une donnée immédiate
//  d'un octet occupe l'octet bas de son mot d'extension ([B] M68000PM/AD rev. 1, § 2.2.18,
//  table 2-3, extern/datasheets/M68000PM_AD_Rev_1_Programmers_Reference_Manual_1992.pdf,
//  SHA-256 06220243…) ; les assembleurs y mettent un octet haut nul ou $FF (extension de
//  signe de gas : [C] EmuTOS 512 Ko UK, $E1540A, `157C FF80 0013`, exécuté au démarrage).
//  Autre chose ne sort pas d'un assembleur (convention retenue ici, pas une règle du processeur ;
//  un programme réel qui la contredirait la ferait changer). Un ORI.B ou un MOVE.B #imm
//  à octet haut quelconque, un numéro de bit statique hors de 0-7 en mémoire ou de 0-31
//  sur un registre ([B] même manuel, BTST/BCHG/BCLR/BSET : modulo 8 et modulo 32), c'est
//  une chaîne ou une table lue comme du code : il ne vote pas. L'affichage, lui, décode
//  tout comme le processeur.
//
//  Logique pure : le décodeur est un paramètre (Cpu68k::disassemble dans le GUI, une
//  table dans les tests). Testée par neost-selftest (tests/disasm_nav_logic.cpp), sur
//  des programmes synthétiques et sur EmuTOS exécuté (ST et Falcon).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>

namespace neost::dasmnav {

// Une instruction décodée : longueur en octets (paire, au moins 2), validité (le
// désassembleur la reconnaît), vraisemblance (bonne pour remonter), donnée forcée.
struct Insn {
    int  len = 2;
    bool valid = false;
    bool likely = false;     // valid et vraisemblable (cf. en-tête)
    bool data = false;       // mot montré comme une donnée (`dc.w`), repli de l'étape 3
};
using Decoder = std::function<Insn(uint32_t)>;

// Vraisemblance d'un opcode et de son premier mot d'extension (cf. en-tête).
bool plausible68k(uint16_t opcode, uint16_t ext);
// Texte et longueur rendus par le désassembleur de Moira (Cpu68k::disassemble), avec les
// deux premiers mots lus en mémoire → Insn. Moira écrit « dc.w $xxxx; ILLEGAL » pour un
// opcode ou une extension refusés ; les lignes A et F, qu'il écrit aussi en `dc.w`, sont
// donc invalides ici (rares au milieu du code : pièges du TOS, coprocesseur du 68030).
Insn fromDisassembly(const char* text, int len, uint16_t opcode, uint16_t ext);

struct Limits {
    uint32_t lo = 0;            // première adresse du listing (incluse)
    uint32_t hi = 0xFFFFFFu;    // dernière adresse (incluse) : masque d'adresses du bus
    int      maxLen = 10;       // 10 sur 68000, 22 sur 68030
    int      window = 64;       // octets examinés en arrière (étape 2)
    int      knownReach = 1024; // distance maximale d'un début connu (étape 1)
    int      minVotesInData = 2; // ancre déjà incertaine : vote exigé pour ressortir de la donnée
};
Limits limitsFor68000(uint32_t addressMask);
Limits limitsFor68030(uint32_t addressMask);

// Ce que la vue retient d'une trame à l'autre : débuts connus et mots forcés en donnée.
// Borné : au-delà de kCap entrées, on repart de zéro (l'ancre du moment suffit).
struct Memo {
    static constexpr std::size_t kCap = 4096;
    std::vector<uint32_t> known;      // trié
    std::vector<uint32_t> dataWords;  // trié
    std::vector<uint32_t> uncertain;  // trié : lignes obtenues par l'étape 3
    void clear() { known.clear(); dataWords.clear(); uncertain.clear(); }
};

// Ligne précédente : adresse et certitude (faux = étape 3).
struct Step {
    uint32_t addr = 0;
    bool     sure = false;
};

class Listing {
public:
    // `memo` facultatif : sans lui, un mémo interne vit le temps de l'objet.
    Listing(Decoder decode, Limits limits, Memo* memo = nullptr);

    // Début d'instruction sûr : PC, arrêt passé, ligne affichée, symbole. Ignoré hors bornes.
    void addKnown(uint32_t addr);
    const Limits& limits() const { return lim_; }

    Insn at(uint32_t addr);               // mémorisé pour la vie de l'objet
    uint32_t next(uint32_t addr);         // ligne suivante (bornée à hi)
    Step previous(uint32_t addr);         // ligne précédente ; addr inchangée à lo
    uint32_t back(uint32_t addr, int lines);
    uint32_t forward(uint32_t addr, int lines);
    // Lignes affichées à partir de `top`.
    std::vector<uint32_t> lines(uint32_t top, int count);

private:
    // Suite décodée de `from` jusqu'à `target` : dernière instruction avant `target`,
    // ou rien si la suite saute par-dessus ou sort des bornes. `strict` : instructions
    // vraisemblables seulement (vote) ; sinon toute ligne (suite d'un début connu).
    bool chainTo(uint32_t from, uint32_t target, uint32_t& last, bool strict);
    void forceData(uint32_t addr);

    Decoder decode_;
    Limits lim_;
    Memo own_;
    Memo* memo_;
    std::unordered_map<uint32_t, Insn> cache_;
};

// --- La vue du débogueur -------------------------------------------------------------
// `top` : première ligne affichée ; `cursor` : ligne choisie ; `rows` : lignes visibles.
struct View {
    uint32_t top = 0;
    uint32_t cursor = 0;
    int      rows = 24;
};

// Ligne `addr` choisie et centrée : la moitié des lignes au-dessus (moins près de lo).
void center(View& v, Listing& l, uint32_t addr);
// Molette : `lines` lignes (négatif = vers le haut) ; le curseur ne bouge pas.
void scroll(View& v, Listing& l, int lines);
// Flèches : curseur d'une ligne ; la vue suit quand il en sort.
void moveCursor(View& v, Listing& l, int lines);
// Page Haut/Bas : la vue et le curseur avancent de rows - 1 lignes.
void page(View& v, Listing& l, int dir);
// Rang de `addr` dans la vue (0 en haut), -1 si elle n'y est pas.
int rowOf(const View& v, Listing& l, uint32_t addr);
// Les lignes affichées deviennent des débuts connus (appelé à chaque trame).
void remember(const View& v, Listing& l);

// Molette du trackpad : les petits deltas s'accumulent jusqu'à faire une ligne.
int wheelLines(float wheel, float& rest);

}  // namespace neost::dasmnav
