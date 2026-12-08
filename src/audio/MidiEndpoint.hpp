// =============================================================================
//  MidiEndpoint.hpp — Désigner un appareil MIDI hôte SANS ambiguïté.
//
//  Le nom d'affichage ne suffit pas. Deux machines du MÊME MODÈLE branchées
//  ensemble — deux claviers identiques, le cas d'un studio — portent EXACTEMENT le
//  même nom. Les désigner par leur nom, c'est alors ouvrir deux fois le même
//  appareil et laisser l'autre muet, sans que rien ne le dise.
//
//  L'index, lui, ne peut pas servir de solution : il se renumérote dès qu'on
//  débranche un voisin, et une config mémorisée en index se mettrait à piloter le
//  mauvais appareil au branchement suivant. C'est le piège inverse.
//
//  D'où le couple (nom, identifiant unique) :
//    · CoreMIDI fournit kMIDIPropertyUniqueID, stable d'un branchement à l'autre ;
//    · winmm, le chemin d'interface USB (cf. MidiWinmm.hpp) ;
//    · ALSA n'a pas d'identifiant d'appareil (client:port change à chaque
//      branchement) — mais la carte son du client porte l'ADRESSE USB dans son nom
//      long : alsaUid() ci-dessous en tire un identifiant (cf. MidiAlsa.hpp).
//
//  L'appariement ci-dessous marche dans les deux cas, et c'est pour ça qu'il est
//  écrit ICI, en fonction PURE : il se teste sans le moindre appareil branché.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_set>
#include <vector>

namespace neost::midi {

// Un point de terminaison tel que l'hôte le présente.
struct Endpoint {
    std::string name;
    std::string uid;      // vide = l'hôte n'en fournit pas (ALSA)
    // Référence VIVANTE (MIDIEndpointRef, client:port ALSA), 0 = inconnue (winmm) : un
    // synthé logiciel relancé entre deux relevés garde nom et identifiant, mais sa
    // référence est neuve et l'ancienne ne mène plus nulle part.
    std::uintptr_t handle = 0;
};

// Ligne de configuration réellement ouverte par le backend (des lignes peuvent
// manquer si un appareil est absent ou déjà réservé par un autre logiciel).
struct OpenEndpoint {
    std::string name, uid;
    std::size_t configIndex;
    std::uintptr_t handle = 0;   // cf. Endpoint::handle
};

// Le point ouvert est-il ENCORE celui que l'hôte énumère ?
inline bool sameEndpoint(const OpenEndpoint& open, const Endpoint& ep) {
    if (open.handle && ep.handle && open.handle != ep.handle) return false;
    if (!open.uid.empty() || !ep.uid.empty()) return open.uid == ep.uid;
    return open.name == ep.name;
}

// Un appareil VOULU par la configuration.
struct Wanted {
    std::string name;
    std::string uid;      // vide = config d'avant les identifiants, ou hôte sans uid
};

// Pour chaque `want`, l'INDEX du point de terminaison retenu, ou -1 s'il est absent.
// Un même point n'est jamais attribué deux fois : c'est ce qui permet à deux appareils
// homonymes d'être ouverts tous les deux, chacun sur le sien, même sans identifiant.
//
// Deux passes, et l'ordre compte : les correspondances par IDENTIFIANT sont toutes
// résolues AVANT les correspondances par nom. Sinon un appareil désigné par son nom
// pourrait rafler le point de terminaison qu'un autre réclamait par son identifiant —
// le critère fiable doit servir en premier.
inline std::vector<int> matchEndpoints(const std::vector<Wanted>& want,
                                       const std::vector<Endpoint>& have) {
    std::vector<int> out(want.size(), -1);
    std::vector<bool> taken(have.size(), false);
    std::vector<bool> duplicated(want.size(), false);
    std::unordered_set<std::string> configuredIds;

    for (std::size_t w = 0; w < want.size(); ++w) {
        if (want[w].uid.empty()) continue;
        // La première ligne possède l'identifiant. Un doublon ne doit pas
        // récupérer un autre appareil par le repli sur le nom.
        if (!configuredIds.insert(want[w].uid).second) { duplicated[w] = true; continue; }
        for (std::size_t e = 0; e < have.size(); ++e)
            if (!taken[e] && have[e].uid == want[w].uid) { out[w] = int(e); taken[e] = true; break; }
    }
    for (std::size_t w = 0; w < want.size(); ++w) {
        if (out[w] >= 0 || duplicated[w]) continue;
        for (std::size_t e = 0; e < have.size(); ++e)
            if (!taken[e] && have[e].name == want[w].name) { out[w] = int(e); taken[e] = true; break; }
    }
    return out;
}

// La reconnexion à 1 Hz compare les appareils ET les lignes qui les pilotent.
// Un échange entre deux scans peut garder le même nombre de ports ouverts.
inline bool needsReconnect(const std::vector<Wanted>& want, const std::vector<Endpoint>& have,
                           const std::vector<OpenEndpoint>& open) {
    const auto pick = matchEndpoints(want, have);
    std::size_t n = 0;
    for (std::size_t w = 0; w < pick.size(); ++w) {
        if (pick[w] < 0) continue;
        const Endpoint& ep = have[std::size_t(pick[w])];
        if (n >= open.size() || open[n].configIndex != w ||
            !sameEndpoint(open[n], ep)) return true;
        ++n;
    }
    return n != open.size();
}

// Reconnexion SANS rien couper. Pour chaque ligne voulue appariée (`pick`, rendu par
// matchEndpoints), l'index dans `open` du point déjà ouvert qu'elle garde, ou -1 : il
// faut l'ouvrir. Un point de `open` que personne ne garde est à fermer. Jusqu'au
// 2026-12-03 toute reconnexion fermait TOUT, avec panique (All Notes Off) : un port
// Windows tenu par un autre logiciel (MMSYSERR_ALLOCATED), énuméré mais impossible à
// ouvrir, coupait donc les notes des autres appareils à chaque seconde.
// Deux homonymes sans identifiant : chacun garde d'abord la connexion de sa ligne.
inline std::vector<int> keepOpen(const std::vector<int>& pick, const std::vector<Endpoint>& have,
                                 const std::vector<OpenEndpoint>& open) {
    std::vector<int> out(pick.size(), -1);
    std::vector<bool> taken(open.size(), false);
    for (const bool sameLine : {true, false})
        for (std::size_t w = 0; w < pick.size(); ++w) {
            if (pick[w] < 0 || out[w] >= 0) continue;
            const Endpoint& ep = have[std::size_t(pick[w])];
            for (std::size_t o = 0; o < open.size(); ++o) {
                if (taken[o] || !sameEndpoint(open[o], ep)) continue;
                if (sameLine && open[o].configIndex != w) continue;
                out[w] = int(o); taken[o] = true;
                break;
            }
        }
    return out;
}

// Chaque identifiant appartient à la ligne effectivement ouverte, même si un
// homonyme placé plus haut dans la configuration a échoué à l’ouverture.
inline bool learnUids(std::vector<Wanted>& want, const std::vector<OpenEndpoint>& open) {
    bool learned = false;
    for (const auto& ep : open) {
        if (ep.configIndex >= want.size() || ep.uid.empty()) continue;
        Wanted& w = want[ep.configIndex];
        if (!w.uid.empty() || w.name != ep.name) continue;
        const bool taken = std::any_of(want.begin(), want.end(),
                                       [&](const Wanted& item) { return item.uid == ep.uid; });
        if (!taken) { w.uid = ep.uid; learned = true; }
    }
    return learned;
}

// ── ALSA : un identifiant tiré de l'ADRESSE de la carte ───────────────────────
// Sous ALSA, deux claviers du même modèle n'étaient discernables que branchés
// ENSEMBLE (règle « jamais deux fois le même point »). Un seul branché, la première
// ligne de config homonyme le prenait — avec le canal ou le masque de l'autre.
//
// Le séquenceur ne donne rien de stable, mais un client NOYAU appartient à une carte
// (snd_seq_client_info_get_card), et le nom long de la carte se termine par son
// adresse de bus. Pour l'USB, que tous les claviers maîtres utilisent :
//   Source : Linux sound/usb/card.c:526-590 @ v6.6, usb_audio_make_longname — nom long
//       = « <fabricant> <produit> at <chemin>, <vitesse> speed », où <chemin> vient
//       de usb_make_path (include/linux/usb.h:951-957 @ v6.6) :
//       « usb-<bus>-<devpath> », p. ex. « usb-0000:00:14.0-2 » ou « …-1.4 ».
// <bus> est le contrôleur, <devpath> la PRISE (hub compris) : stable d'un
// branchement et d'un démarrage à l'autre tant qu'on garde la même prise — le même
// régime que l'identifiant winmm. Changer de prise change l'identifiant ; le repli
// par nom de matchEndpoints rattrape ce cas.
// Le nom long d'une carte PCI finit de même par son adresse (« … at 0xf7f10000 irq
// 33 ») : l'extraction ci-dessous ne présume pas de l'USB.
//
// Rend l'adresse : ce qui suit le DERNIER « at » jusqu'à la première virgule.
// Vide si le nom long n'en a pas (préréglage du pilote sans chemin, client logiciel).
inline std::string alsaBusAddress(const std::string& longname) {
    const std::size_t at = longname.rfind(" at ");
    if (at == std::string::npos) return {};
    std::string addr = longname.substr(at + 4, longname.find(", ", at + 4) - (at + 4));
    while (!addr.empty() && addr.back() == ' ') addr.pop_back();
    return addr;
}

// Identifiant d'un PORT de séquenceur : adresse de la carte + numéro de port du
// client noyau (un appareil à plusieurs prises MIDI expose un port par prise, et ce
// numéro ne dépend que de l'appareil). Vide quand l'adresse manque : mieux vaut pas
// d'identifiant qu'un identifiant partagé par deux homonymes.
inline std::string alsaUid(const std::string& longname, int port) {
    const std::string addr = alsaBusAddress(longname);
    if (addr.empty() || port < 0) return {};
    return "alsa:" + addr + "/" + std::to_string(port);
}

// Étiquette d'affichage : le nom seul quand il est unique, suffixé « #n » quand
// plusieurs points le partagent. Sans ce suffixe, l'interface montrerait deux lignes
// rigoureusement identiques et l'utilisateur n'aurait aucun moyen de savoir laquelle
// est laquelle.
inline std::string displayLabel(const std::vector<Endpoint>& have, std::size_t idx) {
    if (idx >= have.size()) return {};
    std::size_t total = 0, rank = 0;
    for (std::size_t i = 0; i < have.size(); ++i)
        if (have[i].name == have[idx].name) { ++total; if (i <= idx) ++rank; }
    if (total <= 1) return have[idx].name;
    return have[idx].name + " #" + std::to_string(rank);
}

} // namespace neost::midi
