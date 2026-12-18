// =============================================================================
//  BeamInspect.hpp — la logique de l'inspecteur du faisceau (fenêtre « Beam
//  inspector »), sans fenêtre : point de l'image ↔ ligne et cycle, adresse lue sous le
//  pointeur, écritures d'une ligne, palette au début d'une ligne, cibles « jusqu'à ce
//  point du faisceau ».
//
//  Tout part de ce que le cœur expose déjà : la grille de trame de Machine::beamPosition
//  (core/BeamPos.hpp), la géométrie du tampon du Shifter (Shifter::pixelMap), l'état des
//  lignes de la GLUE (Shifter::inspectLine, modèle VideoGlue porté d'Hatari video.c) et le
//  journal des écritures (core/VideoWriteLog.hpp). Aucune seconde comptabilité.
//
//  ST, STE et Mega seulement : TT et Falcon n'ont ni cycle dans la ligne ni
//  correspondance pixel ↔ faisceau établie ici (cf. BeamPos.hpp) ; la fenêtre le dit.
//  Testé par neost-selftest (tests/beam_inspect_logic.cpp).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "core/BeamPos.hpp"
#include "core/VideoWriteLog.hpp"

class Machine;
namespace neost::breaklist { class List; }

namespace neost::beaminspect {

// Tampon de l'image ↔ grille du faisceau, telle que NeoST TRACE l'image : la colonne x
// du tampon est le cycle visFirstCycle + x / pixelsPerCycle de sa ligne (Shifter.cpp,
// renderGlueFrame : visFirst = début de DE − bordure gauche), la rangée y la ligne
// firstLine + (y − topRow). C'est la convention du tracé, pas une mesure du retard du
// Shifter entre le cycle et le pixel.
struct PixelMap {
    bool valid = false;
    int  width = 0, height = 0;    // tampon du Shifter
    int  topRow = 0;               // rangée de la première ligne affichée nominale
    int  firstLine = 0;            // sa ligne de trame
    int  visFirstCycle = 0;        // cycle de la colonne 0
    int  pixelsPerCycle = 1;       // 1 basse, 2 moyenne, 4 haute résolution
    int  cyclesPerLine = 512, linesPerFrame = 313;
    int  deStartCycle = 56, deEndCycle = 376;   // fenêtre horizontale nominale
    int  displayLines = 200;
    int  bytesPer16Pixels = 8;     // 8 basse (4 plans), 4 moyenne, 2 haute
};

bool pixelToBeam(const PixelMap& m, int x, int y, int& line, int& cycle);
// Point du tampon (fractionnaire) du faisceau ; faux s'il tombe hors du tampon.
bool beamToPixel(const PixelMap& m, int line, int cycle, float& x, float& y);

// État d'une ligne vu par la GLUE (Shifter::inspectLine).
struct LineState {
    bool     known = false;
    int      deStart = -1, deEnd = -1;   // fenêtre DE de la ligne (cycles, convention du modèle)
    uint32_t borderMask = 0;             // glue::BORDERMASK_*
    uint8_t  scrollSnap = 0;             // Shifter lineScrollSnap_ : bit 6 ligne lue, 0-3 décalage fin STE
    bool     displayed = false;          // DE vertical (fenêtre de la GLUE, NO_DE exclu)
};
struct Borders { bool left = false, right = false, top = false, bottom = false; };
Borders bordersOf(const LineState& s, int line, const PixelMap& m);
// Décalage fin STE de la ligne (0-15), −1 si la ligne n'a pas été lue.
int fineScroll(const LineState& s);

// Adresse lue sous le pointeur : seulement sur une ligne sans bordure ouverte ni
// décalage fin (la position du premier mot y est celle de la fenêtre nominale).
// Ailleurs, faux : la fenêtre ne montre que l'adresse de départ de la ligne.
bool addressAt(const PixelMap& m, const LineState& s, const VideoLineFetch& f, int cycle, uint32_t& addr);

// Les écritures datées d'une ligne, dans un journal trié par cycle : [first, last).
std::pair<std::size_t, std::size_t> writesInLine(const std::vector<VideoWrite>& sorted, int cyclesPerLine, int line);
std::vector<VideoWrite> sortedByCycle(const std::vector<VideoWrite>& w);
// Palette au début de la ligne : celle du début de trame, puis les écritures datées avant.
std::array<uint16_t, 16> paletteAtLineStart(const std::array<uint16_t, 16>& frameStart,
                                            const std::vector<VideoWrite>& sorted, int cyclesPerLine, int line);
// Nom court du registre (« palette 3 », « sync », « res », « video base hi »…).
std::string registerName(uint32_t addr);

// « Jusqu'à ce point du faisceau » : trame (compteur de BeamPosition::frames), ligne, cycle.
struct Target { uint64_t frame = 0; int line = 0; int cycle = 0; bool useCycle = true; };
// La prochaine fois que le faisceau passe en (line, cycle) : cette trame s'il est devant,
// la suivante sinon.
Target targetAhead(const BeamPosition& now, int line, int cycle);
Target nextLine(const BeamPosition& now);    // début de la ligne suivante
Target nextFrame(const BeamPosition& now);   // même point, trame suivante
Target nextVbl(const BeamPosition& now);     // début de la trame suivante
bool   reached(const BeamPosition& now, const Target& t);

// Course vers un point du faisceau, machine à l'arrêt, par pas d'instruction qui
// respectent les points d'arrêt comme l'exécution continue (Machine::stepInstruction
// avec honourBreakpoints) : chaque arrêt du CPU passe par la liste unique (`list`,
// core/BreakList : condition des lectures et écritures, laisser passer N, compteur,
// raison) et repart aussitôt s'il est à laisser passer ; un point d'arrêt du DSP arrête.
// Avant la PREMIÈRE tranche, l'appelant fait cpu.clearBreakpointHit() comme « Continue »
// (passage unique sur le point d'arrêt où la machine est arrêtée).
struct RunStop {
    enum class Why { None, Reached, Parked, Breakpoint, DspBreakpoint };
    Why         why = Why::None;   // None : budget épuisé, la course continue à la tranche suivante
    std::string reason;            // raison de la liste (bandeau du débogueur), si connue
};
RunStop runToward(Machine& m, breaklist::List& list, const Target& t, int budget, int addressDigits);
const char* runStopName(RunStop::Why w);

}  // namespace neost::beaminspect
