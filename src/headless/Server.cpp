// =============================================================================
//  Server.cpp — mode serveur du headless : une commande par ligne sur stdin,
//  une réponse par ligne sur stdout.
//
//  POURQUOI. Une boucle d'exploration d'états (planner, fuzzer, Go-Explore)
//  passe son temps à reprendre un état, jouer quelques dizaines de trames et
//  observer. En ligne de commande, chaque itération paie un lancement de
//  processus, un chargement de ROM et un save-state de 1,4 Mo qui fait
//  l'aller-retour par le disque — pour 40 ms d'émulation utile. Ici le
//  processus vit, et les états tiennent dans des emplacements EN MÉMOIRE.
//
//  CONTRAT. Une session serveur doit produire EXACTEMENT les mêmes octets
//  qu'une invocation équivalente de la boucle --frames : même ordre
//  (entrées posées AVANT la trame), même format d'observation (Observe.hpp est
//  partagé), même grammaire de script (JoyScript.hpp est partagé). C'est
//  vérifiable, et c'est vérifié : cf. docs/SERVER.md § acceptation.
//
//  PROTOCOLE (texte, une commande par ligne ; réponse « ok … » ou « err … ») :
//    hello                    identité : version, machine, RAM, médias
//    run N                    exécute N trames, entrées inchangées
//    play SCRIPT              script joystick (JoyScript.hpp) : 1 masque = 1 trame ;
//                             pilote le port 1 et NEUTRALISE le port 0 (comme --joy-script)
//    joy P1 [P0]              état joystick TENU (masques hexa)
//    key make|break SC        touche, scancode ST en hexa (ex. 39 = espace)
//    mouse DX DY BTN          souris relative ; BTN bit0 gauche, bit1 droite
//    peek ADR LEN             LEN octets (≤ 4096) en hexa, sans effet de bord
//    observe                  un échantillon SANS avancer d'une trame
//    save N | load N          emplacement d'état en mémoire
//    export N FICHIER         grave l'emplacement (relisible par --load-state)
//    import N FICHIER         charge un fichier d'état dans un emplacement
//    probe SPEC               ajoute une sonde à chaud (NOM=ADR:LEN)
//    shot FICHIER.ppm         capture d'écran
//    insert A|B FICHIER       change la disquette À CHAUD (.st/.msa/.dim/.stx/.ipf)
//    eject A|B                retire la disquette (lecteur vide)
//    slots                    occupation des emplacements
//    quit                     fin de session
//  Débogage (cf. docs/SERVER.md § 5, « Commandes de débogage ») :
//    break ADDR|SYM           point d'arrêt d'exécution (avant l'instruction)
//    watch SPEC               surveillance mémoire (après l'accès) : ADDR|SYM[:r|w|rw], LO-HI[:r|w|rw]
//    breaks / delete ID|all   liste, retrait (identifiants stables)
//    cont [N]                 jusqu'à un arrêt, N trames au plus (3000 par défaut)
//    step [N] / next / finish instruction(s), par-dessus un appel, jusqu'au retour
//    regs                     registres du processeur
//    poke ADDR HEX            écriture en RAM (jamais ROM ni registre)
//    disasm [ADDR|SYM] [N]    désassemblage
//    symbols FILE [BASE|auto] / sym NAME|ADDR   table de symboles
//    heat on|off|clear|top N  carte de chaleur des accès mémoire
//  « run » et « play » s'arrêtent aussi sur un point d'arrêt ; leur réponse porte
//  alors « stop=… » AVANT les champs d'observation.
//  « run », « play », « load » et « observe » répondent avec les champs
//  d'observation (frame=, screen=, ram=, sondes) : UN aller-retour par rollout.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "headless/Server.hpp"
#include "core/BreakList.hpp"
#include "core/HeatMap.hpp"
#include "core/HeatMapView.hpp"
#include "core/PaintModel.hpp"
#include "core/WatchSpec.hpp"
#include "headless/HeatReport.hpp"
#include "util/HostFile.hpp"
#include "util/JoyScript.hpp"
#include "util/Png.hpp"

#include <algorithm>
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace neost::server {
namespace {

// Un emplacement retient l'état ET le numéro de trame : une cellule d'archive
// qu'on reprend doit reprendre AUSSI sa datation, sinon les trames rapportées
// au pilote ne veulent plus rien dire d'une branche à l'autre.
struct Slot {
    std::vector<uint8_t> data;
    long long            frame = 0;
    uint8_t              joy0  = 0;    // état joystick TENU par le client au moment du save :
    uint8_t              joy1  = 0;    // reprendre une cellule, c'est reprendre aussi ses entrées
    bool                 joyKnown = false;  // false = état importé : le tenu est celui que l'état porte
    bool                 used  = false;
};

// Renvoie false si la ligne n'a pas pu être écrite : un stdout plein ou fermé
// laissait le serveur « répondre » dans le vide et sortir 0 (mesuré sur /dev/full).
// fwrite et non printf : un NUL dans une ligne du client tronquait l'écho.
bool reply(const std::string& s) {
    const bool ok = std::fwrite(s.data(), 1, s.size(), stdout) == s.size()
                 && std::fputc('\n', stdout) != EOF
                 && std::fflush(stdout) == 0;   // le client attend la ligne : jamais de tampon retenu
    if (!ok) std::fprintf(stderr, "[server] cannot write a reply on stdout — stopping\n");
    return ok;
}

// Longueur maximale d'un « run » : celle d'un script (JoyScript::kMaxFrames, ~55 h
// de temps ST). « run 9223372036854775807 » gelait la session sans recours ; un
// fuzz aléatoire a trouvé le cas seul (« run 53453622 »).
constexpr long kMaxRunFrames = 10L * 1000L * 1000L;

// Découpe « verbe reste-de-la-ligne ». Le reste n'est PAS re-découpé : un script
// joystick et un chemin de fichier contiennent des espaces.
//
// Le '\r' est retiré de la LIGNE ENTIÈRE en amont (cf. la boucle) et non du seul
// reste : un client Windows écrivant dans le tuyau en mode texte émet des CRLF,
// et « quit\r » ne se reconnaissait pas — la session ne se terminait jamais.
void splitFirst(const std::string& line, std::string& head, std::string& rest) {
    std::size_t i = 0;
    while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
    std::size_t j = i;
    while (j < line.size() && line[j] != ' ' && line[j] != '\t') ++j;
    head = line.substr(i, j - i);
    while (j < line.size() && (line[j] == ' ' || line[j] == '\t')) ++j;
    rest = line.substr(j);
    while (!rest.empty() && (rest.back() == ' ' || rest.back() == '\t' || rest.back() == '\r'))
        rest.pop_back();
}

// Entier décimal STRICT : le jeton doit être consommé en entier. std::strtol seul
// acceptait « save abc » (slot 0), « load zzz » (slot 0) et « run 1e9 » (UNE
// trame), en répondant « ok » — sur un protocole dont tout l'intérêt est le rejeu
// déterministe, une faute de frappe du pilote corrompait l'archive en silence.
bool parseLong(const std::string& t, long& out) {
    if (t.empty()) return false;
    char* end = nullptr;
    errno = 0;
    const long v = std::strtol(t.c_str(), &end, 10);
    if (errno == ERANGE || end != t.c_str() + t.size()) return false;
    out = v;
    return true;
}

std::vector<std::string> words(const std::string& s) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
        std::size_t j = i;
        while (j < s.size() && s[j] != ' ' && s[j] != '\t') ++j;
        if (j > i) out.push_back(s.substr(i, j - i));
        i = j;
    }
    return out;
}

// Arité STRICTE : « save 0 nimportequoi » répondait « ok » en ignorant la suite —
// la classe de faute que parseLong ferme sur les nombres, rouverte sur le compte.
bool arity(const std::vector<std::string>& a, std::size_t lo, std::size_t hi) {
    return a.size() >= lo && a.size() <= hi;
}

// Pose l'état joystick sur les DEUX chemins (IKBD et pads STE $FF9200/02),
// exactement comme la boucle --frames — un frontend qui n'en poserait qu'un
// rendrait le rejoué au tuyau différent du rejoué en ligne de commande.
void applyJoy(Machine& m, uint8_t p0, uint8_t p1) {
    m.ikbd.setJoystick(p0, p1);
    m.bus.setStePadInput(p0, p1);
    m.cpu.updateIpl();
}


// ---------------------------------------------------------------------------
//  Débogage au tuyau. Le moteur est celui du débogueur du bureau : points d'arrêt
//  et surveillances de Cpu68k, tenus par core/BreakList (comptes, raison de
//  l'arrêt), pas à pas de Machine::stepInstruction, pas par-dessus et retour de
//  Cpu68k::beginStepOver/beginStepOut. Rien de tout cela n'entre dans l'état
//  sauvegardé : un « save » au milieu d'une trame arrêtée est celui du bureau.
// ---------------------------------------------------------------------------

// Budget par défaut de « cont », « next » et « finish » : une minute de temps ST
// à 50 Hz. Un client qui veut attendre davantage le dit (« cont 100000 »).
constexpr long kDefaultContFrames = 3000;
constexpr long kMaxStepInstructions = 1000000;
constexpr int  kMaxDisasm = 256;

std::string hexN(uint32_t v, int digits) {
    char b[16];
    std::snprintf(b, sizeof b, "%0*X", digits, v);
    return b;
}

// Pourquoi la dernière exécution s'est arrêtée, en jetons clé=valeur.
struct StopInfo {
    std::string tokens;     // « stop=break id=1 pc=… » ; vide : pas d'arrêt
};

struct Debugger {
    neost::breaklist::List breaks;
    std::vector<int> ids;          // identifiant STABLE de chaque entrée de `breaks`
    int nextId = 1;
    SymbolTable syms;
    std::unique_ptr<HeatMap> heat;

    int digits(const Machine& m) const { return m.bus.addressMask() > 0xFFFFFFu ? 8 : 6; }

    bool resolve(const Machine& m, const std::string& t, uint32_t& out) const {
        const bool ok = neost::watchspec::parseAddressOrSymbol(
            t, [&](const std::string& n, uint32_t& a) { return syms.lookup(n, a); }, out);
        if (ok) out &= m.bus.addressMask();
        return ok;
    }
    std::string symToken(uint32_t addr) const {
        uint32_t off = 0;
        const std::string n = syms.nameFor(addr, &off);
        if (n.empty()) return {};
        return " sym=" + n + (off ? "+" + std::to_string(off) : std::string());
    }
    // Ajout dans la liste et identifiant stable (une entrée identique garde le sien).
    int add(Machine& m, neost::breaklist::Kind k, uint32_t lo, uint32_t hi) {
        using neost::breaklist::Kind;
        breaks.reconcile(m.cpu);
        ids.resize(breaks.entries().size(), 0);
        if (k == Kind::Exec || k == Kind::Access) hi = lo;
        else if (!m.cpu.normalizeWatchRange(lo, hi)) return -1;
        const std::size_t before = breaks.entries().size();
        if (!breaks.add(m.cpu, k, lo, hi)) return -1;
        ids.resize(breaks.entries().size(), 0);
        const int i = breaks.entries().size() > before ? int(breaks.entries().size()) - 1
                                                       : breaks.find(k, lo, hi);
        if (i < 0) return -1;
        if (ids[std::size_t(i)] == 0) ids[std::size_t(i)] = nextId++;
        return ids[std::size_t(i)];
    }
    int indexOf(int id) const {
        for (std::size_t i = 0; i < ids.size(); ++i) if (ids[i] == id) return int(i);
        return -1;
    }
    // La raison d'un arrêt du moteur ; `resume` : une entrée à laisser passer.
    StopInfo describe(Machine& m, bool& resume) {
        resume = false;
        StopInfo s;
        const int aw = digits(m);
        ids.resize(breaks.entries().size(), 0);
        const neost::breaklist::Stop st = breaks.onStop(m.cpu, aw);
        ids.resize(breaks.entries().size(), 0);
        if (st.known && st.resume) { resume = true; return s; }
        const uint32_t pc = m.cpu.pc() & m.bus.addressMask();
        const uint32_t at = m.cpu.breakpointHitAddr() & m.bus.addressMask();
        std::string id = st.known && st.index >= 0 && std::size_t(st.index) < ids.size()
                       ? " id=" + std::to_string(ids[std::size_t(st.index)]) : std::string();
        if (!st.known) {                               // pas par-dessus, retour : arrêt provisoire
            s.tokens = "stop=step pc=" + hexN(pc, aw) + symToken(pc);
        } else if (!m.cpu.breakpointHitIsWatch()) {
            s.tokens = "stop=break" + id + " pc=" + hexN(pc, aw) + symToken(pc);
        } else {
            uint32_t lo = 0, hi = 0;
            uint8_t kind = 0, access = 0;
            const char* acc = "any";
            if (m.cpu.watchRangeHit(lo, hi, kind, &access))
                acc = access == Cpu68k::WatchWrite ? "write" : "read";
            s.tokens = "stop=watch" + id + " addr=" + hexN(at, aw) + symToken(at) + " access=" + acc
                     + " pc=" + hexN(pc, aw) + symToken(pc);
        }
        return s;
    }
};

// Le processeur est arrêté sur un point d'arrêt : repartir comme « Continue » (le
// point d'arrêt de l'adresse courante passe une fois). Une course par-dessus restée
// en suspens (budget épuisé) est oubliée.
void resumeCpu(Machine& m) {
    m.cpu.cancelStepRun();
    if (m.cpu.breakpointHit()) m.cpu.clearBreakpointHit();
}

// Une trame, ou la fin de la trame interrompue. Rend vrai si la trame est finie ;
// faux si le processeur s'est arrêté (stop rempli). Les entrées « laissées
// passer » (compte de passages) repartent aussitôt, dans la même trame.
bool frameOrStop(Machine& m, Debugger& dbg, StopInfo& stop) {
    m.runFrame();
    while (m.cpu.breakpointHit()) {
        bool resume = false;
        StopInfo s = dbg.describe(m, resume);
        if (!resume) { m.cpu.heatFlush(); stop = s; return false; }
        m.cpu.clearBreakpointHit();
        m.runFrame();
    }
    return true;
}

// Adresse de chargement du programme qui tourne : OSHEADER ($4F2 → _sysbase),
// os_run (+$28) pointe la variable qui tient la page de base courante ; la page de
// base donne p_tbase (+8) et p_tlen (+$C).
// [B] Atari ST/TT/Falcon Compendium (S. Sanders, 1992), « System Variables »
//     _sysbase $4F2 et « OSHEADER » : os_run en +$28, TOS 1.02 et suivants ;
//     « GEMDOS » : BASEPAGE p_tbase +8, p_tlen +$C. TOS 1.00 n'a pas ce champ
//     (variable fixe en $602C sur les versions US/UK) : non pris en charge ici.
//     Mesuré sous EmuTOS 192 Ko (banc run_server_equiv.py) ; non essayé sous un TOS d'Atari.
bool runningTextBase(Machine& m, uint32_t& base, uint32_t& tlen, std::string& err) {
    auto rd32 = [&](uint32_t a) {
        uint32_t v = 0;
        for (int k = 0; k < 4; ++k) v = (v << 8) | observe::read8(m, a + uint32_t(k));
        return v;
    };
    auto rd16 = [&](uint32_t a) { return uint16_t((observe::read8(m, a) << 8) | observe::read8(m, a + 1)); };
    const uint32_t sysbase = rd32(0x4F2);
    if (sysbase == 0 || (sysbase & ~m.bus.addressMask()) != 0) {
        err = "no OSHEADER at _sysbase ($4F2)";
        return false;
    }
    if (rd16(sysbase + 2) < 0x0102) { err = "TOS older than 1.02 has no os_run"; return false; }
    const uint32_t runVar = rd32(sysbase + 0x28);
    const uint32_t bp = rd32(runVar) & m.bus.addressMask();
    if (bp == 0) { err = "no running process"; return false; }
    base = rd32(bp + 8) & m.bus.addressMask();
    tlen = rd32(bp + 0x0C);
    return true;
}

// Taille de TEXT d'un exécutable TOS ($601A), 0 s'il n'en est pas un.
uint32_t prgTextSize(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    uint8_t h[6] = {};
    if (!f.read(reinterpret_cast<char*>(h), 6)) return 0;
    if (h[0] != 0x60 || h[1] != 0x1A) return 0;
    return (uint32_t(h[2]) << 24) | (uint32_t(h[3]) << 16) | (uint32_t(h[4]) << 8) | h[5];
}

}  // namespace

int run(Machine& machine, const Options& opts) {
    observe::ProbeSet set = opts.probes;
    std::vector<Slot> slots(std::size_t(opts.slots > 0 ? opts.slots : 1));
    long long frame = 0;
    // Copie du joystick TENU, amorcée sur la machine et non sur 0 : --joy (et l'état
    // d'un --load-state) y ont déjà posé une entrée. Partir de 0 faisait qu'un
    // « save N ; load N » relâchait le feu de « --server --joy 80 » (mesuré : deux
    // hachages RAM différents pour une paire save/load censée ne rien changer).
    uint8_t   joy0 = 0, joy1 = 0;
    machine.ikbd.hostJoystick(joy0, joy1);
    Debugger dbg;
    dbg.syms = opts.symbols;
    // La carte de chaleur appartient au serveur : détachée avant sa destruction.
    struct HeatDetach { Machine& m; ~HeatDetach() { m.attachHeatMap(nullptr); } } heatDetach{machine};

    std::fprintf(stderr, "[server] ready — %zu slots, %zu probes. Commands on stdin.\n",
                 slots.size(), set.probes.size());

    // Un client mort faisait mourir le serveur par SIGPIPE AVANT la fermeture propre de
    // la trace (fichier tronqué, code de signal). Ignoré, l'écriture échoue en EPIPE,
    // reply() le voit et la boucle sort par le chemin normal.
    // Windows ne définit pas SIGPIPE : le tuyau fermé y échoue directement en écriture.
#ifdef SIGPIPE
    std::signal(SIGPIPE, SIG_IGN);
#endif
    std::string line;
    while (std::getline(std::cin, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        std::string cmd, rest;
        splitFirst(line, cmd, rest);
        if (cmd.empty() || cmd[0] == '#') continue;      // ligne vide ou commentaire
        const std::vector<std::string> a = words(rest);

        auto fields = [&]() { return observe::probeFields(frame, machine, set); };
        auto slotIndex = [&](const std::string& t, std::size_t& out) -> bool {
            long v = 0;
            if (!parseLong(t, v) || v < 0 || std::size_t(v) >= slots.size()) return false;
            out = std::size_t(v);
            return true;
        };

        if (!a.empty() && (cmd == "quit" || cmd == "exit" || cmd == "hello" ||
                           cmd == "observe" || cmd == "slots")) {
            if (!reply("err " + cmd + " expects no arguments")) return 1;
            continue;
        }
        if (cmd == "quit" || cmd == "exit") { return reply("ok bye") ? 0 : 1; }

        if (cmd == "hello") {
            auto media = [&](int d) {
                const std::string& p = machine.fdc.mountedPath(d);
                return p.empty() ? std::string("-") : p;
            };
            if (!reply("ok " + opts.identityHead + " disk=" + media(0) + " diskb=" + media(1)
                       + opts.identityTail)) return 1;
            continue;
        }

        if (cmd == "run") {
            if (!arity(a, 1, 1)) { if (!reply("err run expects exactly one frame count")) return 1; continue; }
            long n = 0;
            if (!parseLong(a[0], n) || n < 0) { if (!reply("err run expects a non-negative frame count")) return 1; continue; }
            if (n > kMaxRunFrames) { if (!reply("err run: at most 10000000 frames per command")) return 1; continue; }
            // Sans point d'arrêt, la boucle d'avant à l'identique (contrat d'équivalence
            // avec --frames). Avec, la trame interrompue ne compte qu'une fois finie.
            resumeCpu(machine);
            StopInfo stop;
            for (long i = 0; i < n; ++i) {
                if (!frameOrStop(machine, dbg, stop)) break;
                ++frame;
            }
            if (!reply("ok " + (stop.tokens.empty() ? std::string() : stop.tokens + " ") + fields())) return 1;
            continue;
        }

        if (cmd == "play") {
            std::vector<uint8_t> masks;
            std::string err;
            if (!joyscript::parse(rest, masks, err)) { if (!reply("err " + err)) return 1; continue; }
            // MÊME ordre que la boucle --frames : l'entrée est posée AVANT la
            // trame qu'elle doit influencer.
            // Un script décrit l'état COMPLET des deux ports, trame par trame : la
            // boucle --frames écrit le port 0 à zéro pendant qu'il joue (setJoystick(0,
            // st)). « play » préservait le port 0 tenu par « joy » — divergence
            // serveur ↔ boucle dès qu'un port 0 est tenu. Même sémantique ici.
            // Un arrêt interrompt le script : le reste n'est pas joué (« frame= » dit
            // où il en était).
            resumeCpu(machine);
            StopInfo stop;
            for (const uint8_t mask : masks) {
                joy0 = 0;
                joy1 = mask;
                applyJoy(machine, joy0, joy1);
                if (!frameOrStop(machine, dbg, stop)) break;
                ++frame;
            }
            if (!reply("ok " + (stop.tokens.empty() ? std::string() : stop.tokens + " ") + fields())) return 1;
            continue;
        }

        if (cmd == "joy") {
            if (!arity(a, 1, 2)) { if (!reply("err joy expects 'P1 [P0]' (hex masks)")) return 1; continue; }
            uint32_t p1 = 0, p0 = 0;
            if (!joyscript::parseHexU32(a[0], p1) || p1 > 0xFF) { if (!reply("err bad port-1 mask")) return 1; continue; }
            if (a.size() > 1 && (!joyscript::parseHexU32(a[1], p0) || p0 > 0xFF)) {
                if (!reply("err bad port-0 mask")) return 1;
                continue;
            }
            joy1 = uint8_t(p1);
            joy0 = uint8_t(p0);
            applyJoy(machine, joy0, joy1);
            if (!reply("ok")) return 1;
            continue;
        }

        if (cmd == "key") {
            uint32_t sc = 0;
            if (!arity(a, 2, 2) || (a[0] != "make" && a[0] != "break")
                || !joyscript::parseHexU32(a[1], sc) || sc == 0 || sc > 0x7F) {
                if (!reply("err key expects 'make|break <ST scancode in hex>'")) return 1;
                continue;
            }
            machine.keyEvent(uint8_t(sc), a[0] == "make");
            machine.cpu.updateIpl();
            if (!reply("ok")) return 1;
            continue;
        }

        if (cmd == "mouse") {
            if (!arity(a, 3, 3)) { if (!reply("err mouse expects 'DX DY BUTTONS'")) return 1; continue; }
            long dx = 0, dy = 0, bt = 0;
            if (!parseLong(a[0], dx) || !parseLong(a[1], dy) || !parseLong(a[2], bt)
                || dx < -32768 || dx > 32767 || dy < -32768 || dy > 32767 || bt < 0 || bt > 3) {
                if (!reply("err mouse expects 'DX DY BUTTONS' (integers, buttons 0-3)")) return 1;
                continue;
            }
            machine.mouseEvent(int(dx), int(dy), (bt & 1) != 0, (bt & 2) != 0);
            machine.cpu.updateIpl();
            if (!reply("ok")) return 1;
            continue;
        }

        if (cmd == "peek") {
            uint32_t addr = 0;
            // Un symbole chargé l'emporte (« counter »), sinon l'hexadécimal d'avant.
            if (!arity(a, 2, 2) || !(dbg.syms.lookup(a[0], addr) || joyscript::parseHexU32(a[0], addr))) {
                if (!reply("err peek expects 'ADDR|SYMBOL LEN' (address in hex)")) return 1;
                continue;
            }
            long len = 0;
            if (!parseLong(a[1], len) || len <= 0 || len > 4096) {
                if (!reply("err peek length must be 1..4096")) return 1;
                continue;
            }
            std::string hex;
            hex.reserve(std::size_t(len) * 2);
            char b[3];
            for (long k = 0; k < len; ++k) {
                std::snprintf(b, sizeof b, "%02X", observe::read8(machine, addr + uint32_t(k)));
                hex += b;
            }
            if (!reply("ok " + hex)) return 1;
            continue;
        }

        if (cmd == "observe") { if (!reply("ok " + fields())) return 1; continue; }

        if (cmd == "save") {
            std::size_t s = 0;
            if (!arity(a, 1, 1) || !slotIndex(a[0], s)) { if (!reply("err save expects a slot index")) return 1; continue; }
            std::vector<uint8_t> saved;
            if (!machine.saveState(saved)) {
                // Le MOTIF de la machine, pas une cause supposée : le refus le plus courant
                // n'est pas un fichier GEMDOS disparu mais une instruction garée (blit HOG à
                // cheval sur la fin de trame, Machine::kParkedReason) — le client doit lire
                // « réessaie plus tard », pas « disque hôte cassé ».
                const std::string why = machine.lastStateError().empty()
                    ? std::string("cannot snapshot the GEMDOS host files")
                    : machine.lastStateError();
                if (!reply("err save: " + why)) return 1;
                continue;
            }
            slots[s].data = std::move(saved);
            slots[s].frame = frame;
            slots[s].joy0  = joy0;
            slots[s].joy1  = joy1;
            slots[s].joyKnown = true;
            slots[s].used  = true;
            if (!reply("ok bytes=" + std::to_string(slots[s].data.size()))) return 1;
            continue;
        }

        if (cmd == "load") {
            std::size_t s = 0;
            if (!arity(a, 1, 1) || !slotIndex(a[0], s)) { if (!reply("err load expects a slot index")) return 1; continue; }
            if (!slots[s].used) { if (!reply("err slot " + a[0] + " is empty")) return 1; continue; }
            const std::vector<uint8_t>& st = slots[s].data;
            // Instruction garée (blit HOG à cheval sur la fin de trame) : « load » remplace
            // TOUT l'état, l'instruction est abandonnée par loadState, une fois l'état
            // accepté ; refusé, il laisse la session intacte.
            if (!machine.loadState(st.data(), st.size())) {
                if (!reply("err load: " + (machine.lastStateError().empty()
                                           ? std::string("state rejected")
                                           : machine.lastStateError()))) return 1;
                continue;
            }
            frame = slots[s].frame;
            // Reprendre une cellule, c'est reprendre AUSSI l'entrée qui y était tenue.
            // Reposer le joystick tenu MAINTENANT (ancienne version) rendait le rejeu
            // dépendant de la branche explorée entre-temps : même cellule, deux
            // hachages RAM différents (mesuré). Pour un état importé (fichier), le
            // tenu est celui que l'état porte (hostJoy_ et les pads STE sont
            // sérialisés) : on le RELIT au lieu de l'écraser — sinon « import ; load »
            // relâchait un feu tenu dans le fichier et le serveur ne valait plus
            // « --load-state FICHIER » (contrat de déterminisme, run_server_equiv.py).
            if (slots[s].joyKnown) {
                joy0 = slots[s].joy0;
                joy1 = slots[s].joy1;
                applyJoy(machine, joy0, joy1);
            } else {
                machine.ikbd.hostJoystick(joy0, joy1);
            }
            if (!reply("ok " + fields())) return 1;
            continue;
        }

        if (cmd == "export") {
            std::size_t s = 0;
            std::string head, path;
            splitFirst(rest, head, path);
            if (head.empty() || path.empty() || !slotIndex(head, s)) {
                if (!reply("err export expects 'SLOT FILE'")) return 1;
                continue;
            }
            if (!slots[s].used) { if (!reply("err slot " + head + " is empty")) return 1; continue; }
            if (const char* conflict = opts.destinationConflict(path, true)) {
                if (!reply("err export: destination conflicts with " + std::string(conflict))) return 1;
                continue;
            }
            const auto& data = slots[s].data;
            std::string error;
            if (!hostfile::replaceContents(path, data.data(), data.size(), error)) {
                if (!reply("err export: " + error + " (" + path + ")")) return 1;
                continue;
            }
            if (!reply("ok bytes=" + std::to_string(slots[s].data.size()))) return 1;
            continue;
        }

        if (cmd == "import") {
            std::size_t s = 0;
            std::string head, path;
            splitFirst(rest, head, path);
            if (head.empty() || path.empty() || !slotIndex(head, s)) {
                if (!reply("err import expects 'SLOT FILE'")) return 1;
                continue;
            }
            // Vérifier le fichier avant de remplacer la cellule. La configuration
            // (dont les médias montés) reste confrontée au moment du « load ».
            std::vector<uint8_t> buf;
            if (!machine.readStateFile(path, buf)) {
                if (!reply("err import: " + machine.lastStateError() + " (" + path + ")")) return 1;
                continue;
            }
            slots[s].data  = std::move(buf);
            slots[s].frame = 0;          // datation inconnue : un fichier ne la porte pas
            slots[s].joy0  = 0;          // entrée tenue : celle que l'état porte,
            slots[s].joy1  = 0;          // relue au « load » (joyKnown = false)
            slots[s].joyKnown = false;
            slots[s].used  = true;
            if (!reply("ok bytes=" + std::to_string(slots[s].data.size()))) return 1;
            continue;
        }

        if (cmd == "probe") {
            observe::ProbeSpec p;
            std::string err;
            if (!observe::parseProbeSpec(rest, p, err) || !observe::addProbe(set, p, err)) {
                if (!reply("err " + err)) return 1;
                continue;
            }
            if (!reply("ok")) return 1;
            continue;
        }

        if (cmd == "shot") {
            if (rest.empty()) { if (!reply("err shot expects a file name")) return 1; continue; }
            if (const char* conflict = opts.destinationConflict(rest, false)) {
                if (!reply("err shot: destination conflicts with " + std::string(conflict))) return 1;
                continue;
            }
            // « .png » (casse indifférente) : PNG compressé, sinon PPM (P6) comme avant.
            const bool png = neost::png::hasPngExtension(rest.c_str());
            if (!(png ? neost::png::write(rest.c_str(), machine.shifter.pixels(),
                                          machine.shifter.width(), machine.shifter.height())
                      : observe::writePpm(rest.c_str(), machine.shifter.pixels(),
                                          machine.shifter.width(), machine.shifter.height()))) {
                if (!reply("err cannot write " + rest)) return 1;
                continue;
            }
            if (!reply("ok")) return 1;
            continue;
        }

        // Changement de disquette À CHAUD, comme la main de l'utilisateur : Fdc::loadImage
        // arme la fenêtre de transition d'Hatari (WPRT forcé ~4 tours), ce qui fait voir
        // le changement de média au TOS (hdv_mediach). Aucune trame ne passe ici : le
        // pilote enchaîne « run » pour laisser le programme le constater.
        if (cmd == "insert" || cmd == "eject") {
            std::string head, path;
            splitFirst(rest, head, path);
            const int d = (head == "A" || head == "a") ? 0 : (head == "B" || head == "b") ? 1 : -1;
            const bool isInsert = cmd == "insert";
            if (d < 0 || (isInsert ? path.empty() : !path.empty())) {
                if (!reply(isInsert ? "err insert expects 'A|B FILE'" : "err eject expects 'A|B'")) return 1;
                continue;
            }
            const std::string letter(1, char('A' + d));
            if (!machine.fdc.driveEnabled(d)) {
                if (!reply("err drive " + letter + " is disconnected (--drive-b off)")) return 1;
                continue;
            }
            if (!isInsert) {
                machine.fdc.eject(d);
                if (!reply("ok drive=" + letter + " path=-")) return 1;
                continue;
            }
            // Un échec laisse le lecteur tel qu'il était (loadImage ne touche le lecteur
            // qu'une fois l'image lue et reconnue) — la raison est sur stderr.
            if (!opts.mountFloppy(d, path)) {
                if (!reply("err cannot mount " + path + " — reason on stderr")) return 1;
                continue;
            }
            if (!reply("ok drive=" + letter + " path=" + machine.fdc.mountedPath(d))) return 1;
            continue;
        }

        if (cmd == "slots") {
            std::size_t used = 0, bytes = 0;
            for (const auto& s : slots) if (s.used) { ++used; bytes += s.data.size(); }
            if (!reply("ok used=" + std::to_string(used) + "/" + std::to_string(slots.size())
                  + " bytes=" + std::to_string(bytes))) return 1;
            continue;
        }


        // ------------------------------------------------------------- débogage
        using neost::breaklist::Kind;
        const int aw = dbg.digits(machine);
        auto err = [&](const std::string& msg) { return reply("err " + msg); };

        if (cmd == "break") {
            uint32_t addr = 0;
            if (a.size() != 1 || !dbg.resolve(machine, a[0], addr)) {
                if (!err("break expects one address (hex) or a loaded symbol")) return 1;
                continue;
            }
            const int id = dbg.add(machine, Kind::Exec, addr, addr);
            if (id < 0) { if (!err("break: refused by the CPU core")) return 1; continue; }
            if (!reply("ok id=" + std::to_string(id) + " kind=exec addr=" + hexN(addr, aw) + dbg.symToken(addr))) return 1;
            continue;
        }

        if (cmd == "watch") {
            // SPEC : la grammaire de --watch (ADDR, LO-HI, suffixe :r|w|rw), et un
            // symbole à la place d'une adresse seule.
            neost::watchspec::Spec sp;
            bool ok = a.size() == 1 && neost::watchspec::parse(a[0], sp);
            if (a.size() == 1 && !ok) {
                std::string where = a[0], type;
                const std::size_t c = where.find(':');
                if (c != std::string::npos) { type = where.substr(c + 1); where = where.substr(0, c); }
                uint32_t addr = 0;
                if (where.find('-') == std::string::npos && dbg.resolve(machine, where, addr)) {
                    ok = neost::watchspec::parse(hexN(addr, 8) + (type.empty() ? std::string() : ":" + type), sp);
                }
            }
            if (!ok) {
                if (!err("watch expects ADDR|SYMBOL[:r|w|rw] or LO-HI[:r|w|rw] (hex)")) return 1;
                continue;
            }
            const Kind k = !sp.range ? Kind::Access : sp.kind == 1 ? Kind::Read : sp.kind == 2 ? Kind::Write : Kind::ReadWrite;
            const uint32_t m = machine.bus.addressMask();
            const int id = dbg.add(machine, k, sp.lo & m, sp.hi & m);
            if (id < 0) {
                if (!err("watch: range wraps around or leaves the address space; split it")) return 1;
                continue;
            }
            const int i = dbg.indexOf(id);
            const auto& e = dbg.breaks.entries()[std::size_t(i)];
            if (!reply("ok id=" + std::to_string(id) + " kind=" + (k == Kind::Access ? "access" : k == Kind::Read ? "read"
                       : k == Kind::Write ? "write" : "readwrite") + " lo=" + hexN(e.lo, aw) + " hi=" + hexN(e.hi, aw))) return 1;
            continue;
        }

        if (cmd == "breaks") {
            if (!a.empty()) { if (!err("breaks expects no arguments")) return 1; continue; }
            dbg.breaks.reconcile(machine.cpu);
            dbg.ids.resize(dbg.breaks.entries().size(), 0);
            std::string out = "ok count=" + std::to_string(dbg.breaks.entries().size());
            for (std::size_t i = 0; i < dbg.breaks.entries().size(); ++i) {
                const auto& e = dbg.breaks.entries()[i];
                if (dbg.ids[i] == 0) dbg.ids[i] = dbg.nextId++;
                const char* kn = e.kind == Kind::Exec ? "exec" : e.kind == Kind::Access ? "access"
                               : e.kind == Kind::Read ? "read" : e.kind == Kind::Write ? "write" : "readwrite";
                out += " " + std::to_string(dbg.ids[i]) + "=" + kn + ":" + hexN(e.lo, aw)
                     + (e.hi != e.lo ? "-" + hexN(e.hi, aw) : std::string()) + ":hits=" + std::to_string(e.hits);
            }
            if (!reply(out)) return 1;
            continue;
        }

        if (cmd == "delete") {
            long id = 0;
            if (a.size() == 1 && a[0] == "all") {
                dbg.breaks.clear(machine.cpu);
                dbg.ids.clear();
            } else if (a.size() == 1 && parseLong(a[0], id) && id > 0 && dbg.indexOf(int(id)) >= 0) {
                const int i = dbg.indexOf(int(id));
                dbg.breaks.remove(machine.cpu, i);
                dbg.ids.erase(dbg.ids.begin() + i);
            } else {
                if (!err("delete expects a breakpoint id (see 'breaks') or 'all'")) return 1;
                continue;
            }
            if (!reply("ok count=" + std::to_string(dbg.breaks.entries().size()))) return 1;
            continue;
        }

        if (cmd == "cont") {
            long n = kDefaultContFrames;
            if (a.size() > 1 || (a.size() == 1 && (!parseLong(a[0], n) || n <= 0 || n > kMaxRunFrames))) {
                if (!err("cont expects an optional frame budget, 1..10000000")) return 1;
                continue;
            }
            StopInfo stop;
            if (machine.cpu.halted()) {
                stop.tokens = "stop=halted pc=" + hexN(machine.cpu.pc() & machine.bus.addressMask(), aw);
            } else {
                resumeCpu(machine);
                for (long i = 0; i < n; ++i) {
                    if (!frameOrStop(machine, dbg, stop)) break;
                    ++frame;
                    if (machine.cpu.halted()) {
                        stop.tokens = "stop=halted pc=" + hexN(machine.cpu.pc() & machine.bus.addressMask(), aw);
                        break;
                    }
                }
                if (stop.tokens.empty())
                    stop.tokens = "stop=frames pc=" + hexN(machine.cpu.pc() & machine.bus.addressMask(), aw)
                                + dbg.symToken(machine.cpu.pc() & machine.bus.addressMask());
            }
            if (!reply("ok " + stop.tokens + " " + fields())) return 1;
            continue;
        }

        if (cmd == "step" || cmd == "next" || cmd == "finish") {
            long n = 1;
            if (cmd == "step" ? (a.size() > 1 || (a.size() == 1 && (!parseLong(a[0], n) || n <= 0 || n > kMaxStepInstructions)))
                              : !a.empty()) {
                if (!err(cmd == "step" ? "step expects an optional instruction count, 1..1000000"
                                       : cmd + " expects no arguments")) return 1;
                continue;
            }
            // Instruction garée au milieu d'un blit à cheval sur deux trames : pas de pas.
            if (machine.parkedInInstruction()) {
                if (!err(cmd + ": the CPU is halted by a blitter transfer; use 'run 1'")) return 1;
                continue;
            }
            if (machine.cpu.halted()) { if (!err(cmd + ": the CPU is halted (double bus fault)")) return 1; continue; }
            StopInfo stop;
            machine.cpu.cancelStepRun();
            const bool armed = cmd == "next" ? machine.cpu.beginStepOver()
                             : cmd == "finish" ? machine.cpu.beginStepOut() : false;
            if (cmd == "finish" && !armed) {
                if (!err("finish: unavailable while the CPU is stopped (STOP) or halted")) return 1;
                continue;
            }
            if (armed) {
                // Course jusqu'au retour (ou un point d'arrêt rencontré en route).
                bool stopped = false;
                for (long i = 0; i < kDefaultContFrames; ++i) {
                    if (!frameOrStop(machine, dbg, stop)) { stopped = true; break; }
                    ++frame;
                }
                if (!stopped) {
                    machine.cpu.cancelStepRun();
                    stop.tokens = "stop=frames pc=" + hexN(machine.cpu.pc() & machine.bus.addressMask(), aw);
                }
            } else {
                // Pas d'instruction : la suivante s'exécute toujours, point d'arrêt ou non ;
                // la trame que le pas termine est comptée.
                for (long i = 0; i < n; ++i) {
                    machine.stepInstruction();
                    if (!machine.frameInProgress()) ++frame;
                    if (machine.cpu.breakpointHit() && machine.cpu.breakpointHitIsWatch()) {
                        bool resume = false;
                        StopInfo s = dbg.describe(machine, resume);
                        if (!resume) { stop = s; break; }
                    }
                }
                machine.cpu.heatFlush();
                if (stop.tokens.empty())
                    stop.tokens = "stop=step pc=" + hexN(machine.cpu.pc() & machine.bus.addressMask(), aw)
                                + dbg.symToken(machine.cpu.pc() & machine.bus.addressMask());
            }
            if (!reply("ok " + stop.tokens + " " + fields())) return 1;
            continue;
        }

        if (cmd == "regs") {
            if (!a.empty()) { if (!err("regs expects no arguments")) return 1; continue; }
            const Cpu68k::ArchState st = machine.cpu.archState();
            std::string out = "ok pc=" + hexN(machine.cpu.pc(), 8) + " sr=" + hexN(st.sr, 4);
            for (int r = 0; r < 8; ++r) out += " d" + std::to_string(r) + "=" + hexN(st.d[r], 8);
            for (int r = 0; r < 8; ++r) out += " a" + std::to_string(r) + "=" + hexN(st.a[r], 8);
            out += " usp=" + hexN(st.usp, 8) + " ssp=" + hexN(st.ssp, 8);
            if (const Cpu68k::Regs030 r3 = machine.cpu.regs030(); r3.cpu030)
                out += " isp=" + hexN(r3.isp, 8) + " msp=" + hexN(r3.msp, 8) + " vbr=" + hexN(r3.vbr, 8)
                     + " cacr=" + hexN(r3.cacr, 8);
            out += std::string(" halted=") + (st.halted ? "1" : "0") + " stopped=" + (st.stopped ? "1" : "0")
                 + " midframe=" + (machine.frameInProgress() ? "1" : "0");
            if (!reply(out)) return 1;
            continue;
        }

        if (cmd == "poke") {
            uint32_t addr = 0;
            if (a.size() != 2 || !dbg.resolve(machine, a[0], addr) || a[1].size() % 2 != 0
                || a[1].empty() || a[1].size() > 2 * 4096) {
                if (!err("poke expects 'ADDR|SYMBOL HEXBYTES' (1..4096 bytes, e.g. 4E71)")) return 1;
                continue;
            }
            std::vector<uint8_t> bytes;
            bool bad = false;
            for (std::size_t k = 0; k < a[1].size(); k += 2) {
                uint32_t v = 0;
                if (!neost::watchspec::parseHex(a[1].substr(k, 2), v) || a[1][k] == '$') { bad = true; break; }
                bytes.push_back(uint8_t(v));
            }
            if (bad) { if (!err("poke: bytes must be hex digits")) return 1; continue; }
            // Tout ou rien : chaque octet doit tomber en RAM (jamais ROM, cartouche, registre).
            const uint32_t m = machine.bus.addressMask();
            std::size_t k = 0;
            while (k < bytes.size() && machine.bus.ramAt((addr + uint32_t(k)) & m)) ++k;
            if (k != bytes.size()) {
                if (!err("poke: $" + hexN((addr + uint32_t(k)) & m, aw) + " is not RAM; nothing written")) return 1;
                continue;
            }
            neost::paint::BusMemory mem(machine.bus, &machine.cpu);   // caches vidés avant écriture
            for (k = 0; k < bytes.size(); ++k) mem.write((addr + uint32_t(k)) & m, bytes[k]);
            if (!reply("ok bytes=" + std::to_string(bytes.size()))) return 1;
            continue;
        }

        if (cmd == "disasm") {
            uint32_t addr = machine.cpu.pc() & machine.bus.addressMask();
            long n = 8;
            if (a.size() > 2 || (a.size() >= 1 && !dbg.resolve(machine, a[0], addr))
                || (a.size() == 2 && (!parseLong(a[1], n) || n <= 0 || n > kMaxDisasm))) {
                if (!err("disasm expects '[ADDR|SYMBOL] [COUNT]' (count 1..256)")) return 1;
                continue;
            }
            // Une instruction par élément, séparés par « | » : ADRESSE OCTETS [<symbole>] TEXTE.
            std::string out = "ok ";
            char text[256];
            for (long i = 0; i < n; ++i) {
                const int len = std::max(2, machine.cpu.disassemble(text, addr));
                std::string bytes;
                for (int k = 0; k < len && k < 22; ++k) bytes += hexN(observe::read8(machine, addr + uint32_t(k)), 2);
                uint32_t off = 0;
                const std::string name = dbg.syms.nameFor(addr, &off);
                if (i) out += "|";
                out += hexN(addr, aw) + " " + bytes + (name.empty() || off ? std::string() : " <" + name + ">")
                     + " " + text;
                addr = (addr + uint32_t(len)) & machine.bus.addressMask();
            }
            if (!reply(out)) return 1;
            continue;
        }

        if (cmd == "symbols") {
            // FICHIER [BASE|auto] : le dernier mot est une base s'il est « auto » ou
            // hexadécimal ET que la ligne entière n'est pas un fichier existant.
            std::string path = rest, baseTok;
            const std::size_t sp = rest.find_last_of(" \t");
            if (sp != std::string::npos) {
                std::ifstream whole(rest);
                if (!whole) { path = rest.substr(0, sp); baseTok = rest.substr(sp + 1);
                              while (!path.empty() && (path.back() == ' ' || path.back() == '\t')) path.pop_back(); }
            }
            if (path.empty()) { if (!err("symbols expects 'FILE [BASE|auto]'")) return 1; continue; }
            uint32_t base = 0;
            const uint32_t tsize = prgTextSize(path);
            if (baseTok == "auto") {
                if (tsize == 0) { if (!err("symbols: 'auto' needs a TOS executable ($601A)")) return 1; continue; }
                uint32_t tlen = 0;
                std::string why;
                if (!runningTextBase(machine, base, tlen, why)) { if (!err("symbols: " + why)) return 1; continue; }
                if (tlen != tsize) {
                    if (!err("symbols: the running process (TEXT " + std::to_string(tlen) + " bytes at $"
                             + hexN(base, aw) + ") is not this program (TEXT " + std::to_string(tsize) + " bytes)")) return 1;
                    continue;
                }
            } else if (!baseTok.empty() && !neost::watchspec::parseHex(baseTok, base)) {
                if (!err("symbols: base must be hex or 'auto'")) return 1;
                continue;
            }
            SymbolTable t;
            if (!t.load(path, base, machine.bus.addressMask())) {
                if (!err("symbols: cannot read a symbol table from " + path)) return 1;
                continue;
            }
            dbg.syms = std::move(t);
            if (!reply("ok count=" + std::to_string(dbg.syms.count()) + " base=" + hexN(base, aw))) return 1;
            continue;
        }

        if (cmd == "sym") {
            if (a.size() != 1) { if (!err("sym expects a symbol name or a hex address")) return 1; continue; }
            uint32_t addr = 0;
            if (dbg.syms.lookup(a[0], addr)) {
                if (!reply("ok addr=" + hexN(addr, aw) + " name=" + a[0])) return 1;
                continue;
            }
            if (!neost::watchspec::parseHex(a[0], addr)) { if (!err("sym: unknown symbol '" + a[0].substr(0, 64) + "'")) return 1; continue; }
            addr &= machine.bus.addressMask();
            uint32_t off = 0;
            const std::string n = dbg.syms.nameFor(addr, &off);
            if (!reply("ok addr=" + hexN(addr, aw) + " name=" + (n.empty() ? std::string("-")
                       : n + (off ? "+" + std::to_string(off) : std::string())))) return 1;
            continue;
        }

        if (cmd == "heat") {
            const std::string sub = a.empty() ? std::string() : a[0];
            if (sub == "on" && a.size() == 1) {
                if (!dbg.heat) {
                    dbg.heat = std::make_unique<HeatMap>();
                    dbg.heat->setDetail(true);          // comptes par cellule : « heat top »
                    machine.attachHeatMap(dbg.heat.get());
                }
                if (!reply("ok heat=on")) return 1;
                continue;
            }
            if (sub == "off" && a.size() == 1) {
                machine.attachHeatMap(nullptr);
                dbg.heat.reset();
                if (!reply("ok heat=off")) return 1;
                continue;
            }
            if (sub == "clear" && a.size() == 1) {
                if (dbg.heat) dbg.heat->clear();
                if (!reply(dbg.heat ? "ok" : "err heat is off (use 'heat on')")) return 1;
                continue;
            }
            long top = 10;
            int only = -1;
            if (sub == "top" && a.size() <= 3 && (a.size() < 2 || (parseLong(a[1], top) && top > 0 && top <= 1000))) {
                if (a.size() == 3) {
                    only = a[2] == "r" ? 0 : a[2] == "w" ? 1 : a[2] == "x" ? 2 : a[2] == "m" ? 3 : -2;
                }
                if (only == -2) { if (!err("heat top: kind must be r, w, x or m")) return 1; continue; }
                if (!dbg.heat) { if (!err("heat is off (use 'heat on')")) return 1; continue; }
                machine.cpu.heatFlush();
                // Une cellule par élément, séparés par « | » : TYPE ADRESSE count=N [pc=… | src=…] [<symbole>].
                static const char kLetter[HeatMap::kKinds] = { 'r', 'w', 'x', 'm' };
                static const char* const kSource[] = { "none", "blitter", "disk", "sound", "host" };
                std::string out = "ok";
                bool first = true;
                for (int k = 0; k < HeatMap::kKinds; ++k) {
                    if (only >= 0 && k != only) continue;
                    for (const auto& h : neost::heatview::hottest(*dbg.heat, k, int(top))) {
                        const uint32_t off = h.cell << HeatMap::kCellShift;
                        const uint32_t addr = neost::heatreport::displayAddress(machine.bus, h.region, off);
                        out += first ? " " : "|";
                        first = false;
                        out += std::string(1, kLetter[k]) + " " + hexN(addr, aw) + " count=" + std::to_string(h.count);
                        const auto kind = HeatMap::Kind(k);
                        if (kind == HeatMap::Read || kind == HeatMap::Write) {
                            const uint32_t pc = dbg.heat->lastPc(kind, h.region, off);
                            out += " pc=" + hexN(pc, aw);
                        } else if (kind == HeatMap::Master) {
                            const auto src = unsigned(dbg.heat->masterSource(h.region, off));
                            out += std::string(" src=") + (src < 5 ? kSource[src] : "?");
                        }
                        out += neost::heatreport::symbolSuffix(dbg.syms, addr);
                    }
                }
                if (!reply(out)) return 1;
                continue;
            }
            if (!err("heat expects 'on', 'off', 'clear' or 'top [N] [r|w|x|m]'")) return 1;
            continue;
        }

        if (!reply("err unknown command '" + cmd.substr(0, 40) + (cmd.size() > 40 ? "…" : "") + "'")) return 1;
    }
    return 0;      // fin de stdin : même sortie que « quit »
}

}  // namespace neost::server
