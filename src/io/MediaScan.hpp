// =============================================================================
//  MediaScan.hpp — Recensement des images montables et TRI PAR PROXIMITÉ.
//
//  Extrait du menu borne (main.cpp), où il vivait sous le nom `kioskScanDisks`,
//  pour être partagé avec le frontend Android : c'est le MODÈLE de la ludothèque
//  (que scanner, dans quel ordre présenter), indépendant de qui le dessine.
//
//  Le tri est ce qui fait la différence à l'usage : les SUITES du jeu monté
//  (face A/B, « Disk 1 of 2 », phases B/C/D) remontent en tête, puis les noms
//  proches, puis l'alphabétique. Sur une borne comme sur un téléphone, on cherche
//  presque toujours la disquette suivante du jeu en cours.
//
//  Le parcours est BORNÉ (profondeur, entrées, temps) : il tourne dans le thread
//  d'interface, et un dossier vaste y figerait l'écran — mesuré à 4,6 s sur un
//  /home de 2,7 M d'entrées, à une touche d'un raccourci du menu borne.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <string>
#include <vector>

namespace neost {

// Longueur du préfixe commun, insensible à la casse.
std::size_t commonPrefixLenCI(const std::string& a, const std::string& b);

// Deux noms de fichier sont-ils des SUITES du même jeu ? Vrai si les noms sont
// identiques SAUF un court jeton central (long préfixe commun + long suffixe
// commun, écart au milieu borné). Rejette « Space Harrier » / « Space Crusade ».
// `a` et `b` sont supposés déjà en MINUSCULES.
bool areSiblingImages(const std::string& a, const std::string& b);

// Deux images sœurs qui ne diffèrent que par un INDICE de disquette : « (Disk 1 of 3) »/« (Disk 2 of 3) »,
// « _a »/« _b », « -D1 »/« -D2 ». Pas l'original et son crack (« [cr Elite] » : Vroom), ni deux compilations
// numérotées (« fuzcd077 »/« fuzcd078 »). Noms en minuscules, sans extension.
bool sameGameOtherDisk(const std::string& a, const std::string& b);

// Les disquettes du jeu auquel appartient `path`, lui compris, dans le même dossier et triées ; `index` = sa place.
// Une archive se groupe avec des archives (« Jeu (Disk 1 of 2).zip »).
std::vector<std::string> gameDisks(const std::string& path, std::size_t& index);

// Bibliothèque déjà triée. Un chemin vide reste seul. Aucun parcours du disque hôte.
std::vector<std::vector<std::size_t>> groupLibraryDisks(const std::vector<std::string>& paths);

// Images montables (.st/.msa/.dim/.stx/.ipf) trouvées récursivement dans `dirs`
// (dédupliquées), triées par proximité au chemin `mounted` (vide = alphabétique).
// `archiveCache` non vide : les archives (.zip, .7z, .st.gz) sont listées aussi, par
// leurs disquettes déjà extraites sous ce dossier (util/ArchiveDisks), sinon par
// elles-mêmes — au frontend de les extraire au montage.
std::vector<std::string> scanDiskImages(const std::vector<std::string>& dirs,
                                        const std::string& mounted,
                                        const std::string& archiveCache = std::string());

}  // namespace neost
