// =============================================================================
//  NetDiskNotice — « This disk needs the network card ».
//
//  Une disquette qui porte le pilote de l'EtherNEC (ENEC.STX de STinG, ENEC.XIF ou
//  ENEC3.XIF de MiNTnet ; io/FloppyCatalog) ne parle au réseau que par cette carte. Carte
//  absente (défaut), le pilote ne la trouve pas et la pile reste sur « resolving... » sans
//  rien dire. À l'insertion, le bureau le dit et propose un bouton qui branche l'EtherNEC
//  et le NAT puis redémarre (requêtes de la fenêtre Configuration, cfgUi.reqEther et
//  reqNat). Rien n'est activé sans clic ; rien n'est dit si la carte est déjà là ; « Not
//  now » vaut pour cette image jusqu'à la fin de la session ; port cartouche pris : dit.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <string>

struct App;
struct ConfigUi;
class Machine;

void drawNetDiskNotice(App& A, Machine& machine, ConfigUi& cfgUi);

// Une ligne d'état pour le harnais --heat-at (commande « state »).
void netDiskLogState(const std::string& tag);
