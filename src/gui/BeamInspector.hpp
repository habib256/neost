// =============================================================================
//  BeamInspector.hpp — la fenêtre « Beam inspector » (ST, STE, Mega ; TT et Falcon :
//  l'image et la ligne). Voir BeamInspector.cpp et core/BeamInspect.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once

struct App;
class Machine;

void drawBeamInspector(App& A, Machine& m);
// Machine à l'arrêt, course vers A.beamRun en cours : avance par pas d'instruction
// jusqu'au point du faisceau, un point d'arrêt ou une surveillance (boucle du bureau).
void beamRunStep(App& A, Machine& m);
