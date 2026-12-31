// =============================================================================
//  Bus.cpp — Implémentation du Memory Map et du dispatch MMIO.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/Bus.hpp"
#include "util/Utf8Io.hpp"
#include "util/Unknowns.hpp"   // NEOST_F : passages dans les chemins [F]
#include "util/Log.hpp"
#include "core/Scheduler.hpp"
#include "core/StateArchive.hpp"
#include "core/Shifter.hpp"
#include "core/YM2149.hpp"
#include "core/MmuGlue.hpp"
#include "core/Cpu68k.hpp"
#include "io/Mfp.hpp"
#include "io/Ikbd.hpp"
#include "io/Fdc.hpp"
#include "core/DmaSound.hpp"
#include "core/Blitter.hpp"
#include "io/Rtc.hpp"
#include "io/MidiAcia.hpp"
#include "io/Scc.hpp"
#include "io/Ne2000.hpp"
#include "io/Isp1160.hpp"
#include "io/Dsp56001.hpp"
#include "core/Crossbar.hpp"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <fstream>

Bus::Bus(std::size_t ramBytes, MachineType profile) : machine(profile) {
    ramBytes = machineRamBytes(profile, ramBytes);
    ram.assign(ramBytes, 0);
}

// [C, contrat du pilote] EmuTOS bios/nova.c, detect_nova : ET4000 sur le GAL
// Mega STE, y compris dans le TT ($FEDC0000 et $FEC00000). Sur Mega STE
// l'octet haut n'est pas câblé ; normalizeAddress applique déjà ce masque.
void Bus::setNovaEnabled(bool enabled) {
    nova_.setEnabled(enabled && (machine == MachineType::Tt || machine == MachineType::MegaSte));
}

// Save-state : la RAM (gros bloc, taille préfixée par vec → le load restaure aussi la
// bonne taille) PUIS l'état MMIO/config RUNTIME du Bus. NE SONT PAS sérialisés :
//  - rom        : image ROM, rechargée depuis son fichier (pas du state).
//  - cartPath_  : chemin fichier (rechargé par le frontend, pas de l'état machine).
//  - ioFault_ / ioFaultMachine_ / ioFaultBuilt_ : carte de bus error PUREMENT DÉRIVÉE
//    (reconstruite à la demande depuis `machine` + `fpu.present` via buildIoFault) → on
//    laisse ioFaultBuilt_ à sa valeur ; le premier accès MMIO après load la régénère.
// `cart`, EN REVANCHE, EST sérialisée depuis la v7 : ce n'est pas qu'une image immuable,
// le HD GEMDOS y écrit l'ANCIEN vecteur GEMDOS (GemdosHd::sysInit, CART_OLDGEMDOS) —
// donc de l'état machine runtime, sans lequel la RAM restaurée pointe sur un port
// cartouche dépeuplé. L'empreinte d'en-tête refuse de toute façon un rechargement croisé.
void Bus::serialize(StateArchive& ar) {
    if (machine == MachineType::Tt) {
        uint32_t installed = static_cast<uint32_t>(ram.size());
        ar(installed);
        ar.check(installed == ram.size(), "TT ST-RAM size differs from header");
        ar.raw(ram.data(), ram.size());
    } else {
        // L'en-tête a confronté la taille : le corps n'en change pas (un frontend tient un
        // pointeur sur cette RAM, cf. retro_get_memory_data).
        const std::size_t installed = ram.size();
        ar.vec(ram);
        ar.check(ram.size() == installed, "ST-RAM size differs from header");
    }
    ar.vec(cart);   // cf. en-tête : porte le vecteur GEMDOS sauvegardé, pas qu'une image
    // La cartouche est décodée par read8Slow AVANT le MMIO, pour tout
    // addr < CART_BASE + cart.size() (Bus.cpp:369 → 373). loadCart plafonne l'image à
    // la fenêtre matérielle 128 Ko ($FA0000-$FC0000) mais ar.vec ne borne que par les
    // octets restants du buffer : un .state forgé (CRC recalculé) portant un cart plus
    // grand masquerait les registres $FF8xxx avec des octets de cartouche. On réapplique
    // le même plafond ici — l'échec rejoue le backup (Machine::loadState).
    ar.check(cart.size() <= (stmap::CART_END - stmap::CART_BASE),
             "Bus::cart.size() dépasse la fenêtre cartouche 128 Ko");
    // Taille RAM restreinte aux configs réelles (celles que ramBanks découpe en deux
    // banques 128K/512K/2M) : la ligne `default` de ramBanks
    // (b0 = taille brute) suppose une puissance de deux — un .state forgé portant
    // p.ex. 2,5 Mo rendrait tous les masques `r & (ramSz-1)` du remappage RAS/CAS
    // faux (aliasing corrompu), sans jamais réactiver le raccourci mmuFastLimit_.
    {
        const std::size_t kb = ram.size() / 1024;
        ar.check((ram.size() % 1024) == 0
                 && (kb == 128 || kb == 256 || kb == 512 || kb == 640
                     || kb == 1024 || kb == 2048 || kb == 2176 || kb == 2560
                     || kb == 4096 || (machine == MachineType::Tt && kb == 10240)
                     || (machine == MachineType::Falcon && kb == 14336)),
                 "Bus::ram.size() hors des configs ST supportées");
    }

    // Profil machine + config ROM/TOS chargée.
    auto savedMachine = machine;
    ar(savedMachine);
    ar.check(savedMachine == machine, "Bus machine disagrees with state header");
    if (machine == MachineType::Tt) {
        ar.raw(ttRam.data(), ttRam.size());
        ar(ttVideoMode_); ar(ttPalette_);
        ar(ttSccDmaAddress_); ar(ttSccDmaCount_);
        ar(ttSccDmaControl_); ar(ttSccDmaLanes_); ar(ttSccDmaResidue_);
        ar.check((ttSccDmaControl_ & 0x3C) == 0 && ttSccDmaLanes_ < 8,
                 "TT SCC DMA control or residue lanes out of range");
    }
    // v88 : RAM rapide du Falcon à 68040 générique. Absente du format du 68030 (aucun
    // octet de plus), sa taille est confrontée par l'en-tête (Machine::serializeState).
    if (falconDfb1()) {
        ar(dfbControl_); ar(dfbSpiControl_); ar(dfbSpiDone_);
        ar.check(dfbSpiControl_ <= 3, "DFB1 SPI control outside range");
    }
    if (falconFastRam()) ar.raw(ttRam.data(), ttRam.size());
    // La ROM n'est pas dans l'état : l'en-tête a confronté version et empreinte, le corps
    // ne les change pas.
    { uint32_t base = romBase; ar(base); ar.check(base == romBase, "TOS base differs from the session"); }
    { uint16_t ver = tosVersion; ar(ver); ar.check(ver == tosVersion, "TOS version differs from the session"); }

    // Overlay de boot (route $0-$7 vers la ROM tant qu'actif).
    ar(bootOverlay);
    ar(gameCart);                          // v52 : registre « gamecart » STE ($FF9000)

    // Latch du bus de données (relu par la zone RAM « void » — cf. cpuDb).
    ar(cpuDb);
    ar(videoBusClock); ar(videoBusWord); ar(videoBusNext); ar(videoBusCount);
    ar.check(videoBusNext < kVideoBusHistory && videoBusCount <= kVideoBusHistory,
             "video bus history outside bounds");

    // Fenêtres de comptage bus du blitter non-hog (bookkeeping possédé par le Bus).
    ar(blitterWinStart);
    ar(blitterWinEnd);
    ar(blitterCountCpu);

    // Registre Cache/CPU MegaSTE ($FF8E21) + contenu du cache externe 16 Ko.
    ar(megaSteCacheCtrl);
    ar(megaSteCache);       // struct POD (valid/tag/value)

    // Coprocesseurs / gate / pads : classes triviales à état interne.
    ar(fpu);                // inclut fpu.present (la carte ioFault_ se rebâtit au besoin)
    fpu.fixSerializedBools(ar);   // copie EN BLOC → booléens hors de portée d'operator()
    ar.check(fpu.stateValid());   // index du tampon CIR : cf. Fpu::stateValid
    ar(scu);
    ar(stePads);
    stePads.fixSerializedBools(ar);   // idem

    // Largeur d'accès MMIO en cours : 1 entre deux accès. Les états écrits avant la garde
    // AccessWidth peuvent porter un 2 resté après une bus error ; la copie de secours d'un
    // chargement, elle, rend l'accès garé tel quel.
    ar(ioAccessWidth_);
    if (ar.loading() && !ar.backup()) ioAccessWidth_ = 1;

    // ar(fpu) a restauré fpu.present en CONTOURNANT setFpuPresent (seul poseur de
    // ioFaultBuilt_=false) : si la session avait déjà bâti la carte de bus-errors
    // avec l'autre valeur, $FFFA40-$FFFA5F garderait le mauvais statut → rebâtir.
    if (ar.loading()) ioFaultBuilt_ = false;
}

// Broche /RESET du 68000 (instruction RESET, $4E70). Port de customreset()
// ([D] cpu/hatari-glue.c:54 @ f0736b24) : IKBD, Glue vidéo, PSG et FDC repartent à zéro, le CPU
// et l'ordonnanceur NON (seule la ligne /RESET des périphériques est assertée).
// Sans cela, un loader de jeu/démo qui fait « reset » pour faire taire la machine
// héritée du TOS gardait le YM en train de jouer, les timers MFP du TOS armés (IRQ
// parasites dans son propre code), le moteur disquette en rotation et la Glue sur la
// fréquence/résolution précédente.
void Bus::peripheralReset() {
    resetNova(false);
    gameCart = false;                      // GAMECART effacé par RESB (netlist 4081P10)
    stePads.resetSelect();                 // JOYWE remis à 1 par le reset (cf. StePads.hpp)
    if (ikbd && machineHasKeyboardReset(machine)) ikbd->resetHw();   // IKBD_Reset(false) : SCI + boot ROM
    // Fréquence + résolution posées EN DIRECT, sans repasser par le bus. C'est bien ce
    // que fait Hatari : Video_Reset_Glue appelle IoMem_WriteByte, documenté « write 8-bit
    // byte into IO memory space WITHOUT interception » ([D] includes/ioMem.h:86 @ f0736b24) — un simple
    // IoMem[addr] = v, qui n'appelle jamais Video_Sync_WriteByte. Router par Bus::write8
    // injectait au contraire un événement freq DATÉ dans la machine d'états de la Glue
    // (celle qui pilote la détection des retraits de bordure) à chaque « reset », plus
    // des wait-states de bus qu'Hatari n'ajoute pas.
    // + sur STE, ce que RESB efface aussi dans le GST MCU ($FF820F, base vidéo, NOSCROLL) :
    // [B] ST-4081 feuilles 10 et 12, détail dans Shifter::resetGlue. Le son DMA s'arrête :
    // PORB suit la broche RESET (feuilles 9, 7 et 1), SNDON, le contrôle, le début, la fin et
    // le compteur tombent (feuilles 13, 14 et 17) : DmaSound::resbReset. Mega STE : même
    // fil, même effet (tracé cité devant DmaSound::resbReset).
    if (shifter) shifter->resetGlue(mfp && !mfp->colorMonitor());   // $FF820A = 0 + $FF8260
    if (dmasnd && (machine == MachineType::Ste || machine == MachineType::MegaSte)) {
        dmasnd->steNetlist = machine == MachineType::Ste;
        dmasnd->resbReset();
    }
    if (psg)     psg->reset();             // PSG_Reset
    if (mfp)     mfp->resetChip();         // MFP_Reset_All
    // [B] Netlist 4051/ST-4082 : /RESET efface les verrous BUSY et HOG du blitter, donc un blit en
    // cours (cf. Blitter::reset, qui garde registres et compteurs). Après le MFP : IER nul, le front
    // de GPIP3 ne laisse pas de requête. Sinon le blit continuait d'écrire la RAM pendant l'amorçage.
    // [D] Hatari customreset (cpu/hatari-glue.c:49-77 @ 36a8acf0) n'y touche pas : la netlist prime.
    if (blitter) blitter->reset(/*cold=*/false);
    if (mfpTt) {
        mfpTt->resetChip();
        ttScsi.reset();
        ttScsi.syncIrq(*this);
        resetTtSccDma();
        if (scc) scc->reset();
    }
    if (fdc)     fdc->reset(/*cold=*/false);   // FDC_Reset(false)
    // [B] Mega STE, schéma rév. 2 (sha256 db281030…) f. 1 : la broche RESET du 68000 est XRESET, aussi broche 11 de U011.
    // SYSCTL.DOC (sha256 ccf64bcf…) : tous les termes de C8S et de CE portent RST, donc 8 MHz et cache coupé.
    // SCCCTL.DOC (sha256 ca57650b…) : XRD et XWR tombent ensemble sous XRESET, le reset matériel du SCC.
    // La FPU a son propre fil (XFPURST, f. 2) : elle garde son état. [D] Hatari customreset
    // (cpu/hatari-glue.c:49-77 @ 36a8acf0) ne touche ni l'un ni l'autre.
    if (machine == MachineType::MegaSte) {
        wrMsteCtl(0xFF8E21, 0);
        if (scc) scc->reset();
    }
}

bool Bus::loadTos(const std::string& path, MachineType targetMachine) {
    std::ifstream f(neost::u8::path(path), std::ios::binary | std::ios::ate);
    if (!f) {
        neost::log::err("[Bus] TOS not found: %s\n", path.c_str());
        return false;
    }
    const std::streamsize n = f.tellg();
    // tellg() peut renvoyer -1 (taille indéterminable) OU 2^63-1 (répertoire sous
    // Linux) → resize géant. Borne haute : la fenêtre ROM à $E00000 fait 1 Mo.
    constexpr std::streamsize kMaxTos = 1024 * 1024;
    if (n <= 0 || n > kMaxTos) {
        neost::log::err("[Bus] invalid TOS (%lld B, max %lld B): %s\n",
                        static_cast<long long>(n), static_cast<long long>(kMaxTos), path.c_str());
        return false;
    }
    f.seekg(0);
    std::vector<uint8_t> img(static_cast<std::size_t>(n));
    if (!f.read(reinterpret_cast<char*>(img.data()), n)) {
        neost::log::err("[Bus] cannot read complete TOS: %s\n", path.c_str());
        return false;
    }
    return loadTosImage(std::move(img), targetMachine, path);
}

bool Bus::loadTosImage(std::vector<uint8_t> img, MachineType targetMachine, const std::string& path) {
    if (img.empty() || img.size() > 1024u * 1024u) return false;
    const uint16_t ver = tosHeaderVersion(img.data(), img.size());
    if (const char* target = tosUnsupportedMachine(ver, tosHeaderIsEmuTos(img.data(), img.size()),
                                                   img.size(), targetMachine)) {
        neost::log::err("[Bus] TOS %X.%02X requires %s hardware, selected profile is %s: %s\n",
                        ver >> 8, ver & 0xFF, target, machineName(targetMachine), path.c_str());
        return false;
    }

    bool baseFromHeader = false;
    const uint32_t base = tosImageBase(img.data(), img.size(), &baseFromHeader);
    if (machineHas68030(targetMachine) &&
        (!baseFromHeader || base != stmap::ROM_E00000 || img.size() != 512u * 1024u)) {
        neost::log::err("[Bus] %s requires a 512 KB TOS image linked at $E00000: %s\n", machineName(targetMachine), path.c_str());
        return false;
    }
    rom = std::move(img);
    romBase = base;
    if (!baseFromHeader)
        neost::log::err("[Bus] TOS header gives no valid os_base: placed by size at $%06X\n",
                        romBase);
    // [D] Hatari tos.c:1043 @ f0736b24 admet jusqu'à 224 Ko à $FC0000, mais la fenêtre
    // décodée n'y fait que 192 Ko (romWindowSize) et le chemin rapide de read8 servirait
    // rom[] au-delà, sur $FF0000-$FF7FFF qui doit fauter : on ne garde que la fenêtre.
    if (romBase == stmap::ROM_FC0000 && rom.size() > 0x30000u) {
        neost::log::err("[Bus] TOS at $FC0000 larger than the 192 KB ROM window: "
                                "%zu bytes beyond $FEFFFF dropped\n", rom.size() - 0x30000u);
        rom.resize(0x30000u);
    }
    // Version du TOS : mot big-endian de l'en-tête à l'offset 2 (cf. adjustMachineForTos).
    tosVersion = ver;
    // Vecteurs reset $0-$7 : le GLUE les mappe sur la ROM en permanence — on les
    // recopie en RAM dès le chargement (et à chaque reset, cf. seedResetVectors).
    seedResetVectors();
    if (neost::log::verbose())   // terminal sobre du GUI : le résumé de la machine le dit
        neost::log::err("[Bus] TOS loaded: %s (%zu KB @ $%06X, version $%04X)\n",
                        path.c_str(), rom.size() / 1024, romBase, tosVersion);
    return true;
}

bool Bus::loadCart(const std::string& path) {
    std::ifstream f(neost::u8::path(path), std::ios::binary | std::ios::ate);
    if (!f) {
        neost::log::err("[Bus] cartridge not found: %s\n", path.c_str());
        return false;
    }
    const std::streamsize n = f.tellg();
    const std::size_t maxSize = stmap::CART_END - stmap::CART_BASE;   // 128 Ko
    // Image .STC : les 128 Ko de la ROM précédés d'un en-tête factice de 4 octets
    // (0x20004 octets en tout), qu'on saute. Avant, la borne de 128 Ko la refusait
    // (« invalid cartridge ») — Cumana OS-9, SYSINFO.STC.
    // [D] Hatari cart.c:67-84 @ f0736b24 — même taille exacte, même saut.
    const bool stc = static_cast<std::size_t>(n) == maxSize + 4;
    if (n <= 0 || (static_cast<std::size_t>(n) > maxSize && !stc)) {
        neost::log::err("[Bus] invalid cartridge (%lld B, max %zu B, or %zu B for .STC): %s\n",
                        static_cast<long long>(n), maxSize, maxSize + 4, path.c_str());
        return false;
    }
    // Lu dans un tampon À PART : une lecture courte (fichier tronqué pendant la
    // lecture, support défaillant) refuse l'image et laisse la cartouche précédente
    // en place, comme les refus de taille ci-dessus. On posait ce qui avait été lu,
    // le reste à zéro, sans le dire. [D] Hatari file.c File_ReadAsIs @ f0736b24 garde
    // le compte réel de fread, que Cart_LoadImage juge ensuite.
    f.seekg(stc ? 4 : 0);
    std::vector<uint8_t> image(stc ? maxSize : static_cast<std::size_t>(n));
    f.read(reinterpret_cast<char*>(image.data()), static_cast<std::streamsize>(image.size()));
    if (static_cast<std::size_t>(f.gcount()) != image.size()) {
        neost::log::err("[Bus] cartridge read failed (%lld of %zu B): %s\n",
                        static_cast<long long>(f.gcount()), image.size(), path.c_str());
        return false;
    }
    cart.swap(image);

    // Le magic du long word de tête révèle le type de cartouche (cf. stmap).
    const uint32_t magic = cart.size() >= 4
        ? (uint32_t(cart[0]) << 24) | (uint32_t(cart[1]) << 16) |
          (uint32_t(cart[2]) << 8)  |  uint32_t(cart[3])
        : 0;
    const char* kind = magic == 0xFA52235F ? "diagnostic (jump to $FA0004 at reset)"
                     : magic == 0xABCDEF42 ? "application (launched by TOS)"
                     : "unknown (no magic)";
    cartPath_ = path;
    neost::log::err("[Bus] cartridge loaded: %s (%zu KB @ $FA0000, magic $%08X, %s)\n",
                    path.c_str(), cart.size() / 1024, magic, kind);
    return true;
}

void Bus::ejectCart() {
    // Sans chemin, ce n'est pas une cartouche de l'utilisateur mais le pilote du disque dur
    // GEMDOS (posé par GemdosHd, retiré puis réinstallé à chaque reconfiguration) : le dire
    // « cartridge ejected: » avec un nom vide, c'était du bruit — on se tait.
    if (!cart.empty() && !cartPath_.empty())
        neost::log::err("[Bus] cartridge ejected: %s\n", cartPath_.c_str());
    cart.clear();
    cartPath_.clear();
}

// -----------------------------------------------------------------------------
//  Décodage de banques MMU (port fidèle de Hatari stMemory.c).
//
//  Le MMU de l'ST traduit une adresse LOGIQUE (vue CPU/Shifter) en adresse
//  PHYSIQUE dans les puces RAM via les lignes RAS/CAS. Quand le registre de config
//  $FF8001 déclare une banque plus GRANDE que la puce réellement posée, les lignes
//  d'adresse hautes ne sont pas câblées → l'accès « aliase » dans la puce. C'est
//  exactement ce dont se servent les tests de RAM (Test Kit) pour mesurer la taille
//  installée : ils règlent $FF8001 au max puis écrivent/relisent en haut de chaque
//  banque. Sans ce décodage, NeoST renvoyait 0 et le sizing échouait.
// -----------------------------------------------------------------------------
namespace {
    constexpr uint32_t BANK_128 = 128u * 1024;
    constexpr uint32_t BANK_512 = 512u * 1024;
    constexpr uint32_t BANK_2M  = 2048u * 1024;

    // 2 bits de $FF8001 → taille d'une banque MMU (00=128K, 01=512K, 10=2M, 11=invalide).
    // [B] Atari ST Engineering Hardware Specification, 7 janv. 1986, § 9, p. PDF 29 (impr. 27) :
    // « 11 » y est « Reserved » pour l'une et l'autre banque.
    uint32_t mmuConfSize(uint8_t c) {
        switch (c & 3) { case 0: return BANK_128; case 1: return BANK_512; case 2: return BANK_2M; }
        return 0;
    }
    // Taille de la banque 0 (bits 2-3 de $FF8001). STE : la sélection RAM du GST
    // MCU ne regarde que RS3 puis RS2 (netlist 4081P18, multiplexeurs SAB sur RS3B) —
    // RS3 = 1 prend le chemin 2 Mo quel que soit RS2, donc « 11 » vaut 2 Mo ; sur
    // ST, « 11 » reste invalide (banque vide, modèle Hatari). Mega STE : même puce ([B] schéma rév. 2 f. 5, U501).
    uint32_t mmuBank0Size(uint8_t conf, MachineType m) {
        const uint8_t c = (conf >> 2) & 3;
        return (machineIsSte(m) && c == 3) ? BANK_2M : mmuConfSize(c);
    }
    // RAM physiquement posée → taille des 2 banques (cf. STMemory_RAM_SetBankSize).
    void ramBanks(std::size_t bytes, uint32_t& b0, uint32_t& b1) {
        switch (bytes / 1024) {
            case 128:  b0 = BANK_128; b1 = 0;        break;
            case 256:  b0 = BANK_128; b1 = BANK_128; break;
            case 512:  b0 = BANK_512; b1 = 0;        break;
            case 640:  b0 = BANK_512; b1 = BANK_128; break;
            case 1024: b0 = BANK_512; b1 = BANK_512; break;
            case 2048: b0 = BANK_2M;  b1 = 0;        break;
            case 2176: b0 = BANK_2M;  b1 = BANK_128; break;   // 2M + 128K
            case 2560: b0 = BANK_2M;  b1 = BANK_512; break;   // 2M + 512K
            case 4096: b0 = BANK_2M;  b1 = BANK_2M;  break;
            default:   b0 = static_cast<uint32_t>(bytes); b1 = 0; break;
        }
    }
    // STF / Mega STF : remappage RAS/CAS (STMemory_MMU_Translate_Addr_STF).
    uint32_t mmuXlatSTF(uint32_t a, uint32_t ramSz, uint32_t mmuSz) {
        uint32_t r;
        if (ramSz == BANK_2M) {
            if      (mmuSz == BANK_2M)  r = a;
            else if (mmuSz == BANK_512) r = ((a & 0xffc00) << 1) | (a & 0x7ff);
            else                        r = ((a & 0x7fe00) << 2) | (a & 0x7ff);
        } else if (ramSz == BANK_512) {
            if      (mmuSz == BANK_2M)  r = ((a & 0xff800) >> 1) | (a & 0x3ff);
            else if (mmuSz == BANK_512) r = a;
            else                        r = ((a & 0x3fe00) << 1) | (a & 0x3ff);
        } else {  // ramSz == BANK_128
            if      (mmuSz == BANK_2M)  r = ((a & 0x7f800) >> 2) | (a & 0x1ff);
            else if (mmuSz == BANK_512) r = ((a & 0x3fc00) >> 1) | (a & 0x1ff);
            else                        r = a;
        }
        return r & (ramSz - 1);                 // contenu dans la puce (aliasing)
    }
    // STE / Mega STE : RAS/CAS entrelacés (STMemory_MMU_Translate_Addr_STE).
    // [B] ST-4081 rév. A (ST4081S.PDF, sha256 935c4dd9), feuilles 23 à 25 : chaque broche MADn porte deux bits voisins,
    //     A(2n+1) et A(2n+2), quelle que soit la configuration ; MAD8 = A17/A18, MAD9 = A19/A20. Une puce plus petite ignore
    //     ses broches hautes, donc les bits hauts de l'adresse : le masque ci-dessous.
    uint32_t mmuXlatSTE(uint32_t a, uint32_t ramSz, uint32_t mmuSz) {
        uint32_t r;
        if (ramSz == BANK_2M)        r = a & (mmuSz == BANK_2M ? 0xffffffffu : 0x1fffff);
        else if (ramSz == BANK_512)  r = (mmuSz == BANK_512) ? a : (a & 0x7ffff);
        else                         r = (mmuSz == BANK_128) ? a : (a & 0x1ffff);
        return r & (ramSz - 1);
    }
}

// Traduit une adresse logique RAM (<4Mo) en index physique dans ram[], ou -1 si
// la banque visée n'est pas peuplée (→ zone « void » : on relit le dernier mot du
// bus de données [cpuDb], l'écriture est perdue — cf. Hatari VoidMem_*).
int64_t Bus::mmuTranslate(uint32_t addr) const {
    if (machineHas68030(machine)) return addr < ram.size() ? static_cast<int64_t>(addr) : -1;
    const uint8_t conf = glue ? glue->memConfig_ : memConfigForBytes(ram.size());
    const uint32_t mmuB0 = mmuBank0Size(conf, machine);
    // STMemory_MMU_ConfToBank (Hatari) : seuls le ST/Mega ST (Config_IsMachineST,
    // MMU non-IMP) utilisent les bits 0-1 pour la banque 1 ; STE/Mega STE (IMP)
    // ignorent ces bits et calquent la banque 1 sur la banque 0.
    //
    // Banques MIXTES sur STE (2176/2560 Ko = 2 Mo + 128/512 Ko), arbitré le 2026-10-20.
    // Ce que le matériel réel dit :
    //  · FAQ ST comp.sys.atari.st § 3.1.1 (atari.org/hosted/quickfaq/stfaq_3.htm) :
    //    « Because of a bug in TOS, STEs will not recognize a 2.5Mb configuration
    //    (2x256Kb + 2x1Mb) without a small bootup program like silkboot2e or simmfix ».
    //  · Usenet 1991 (CFN 13/0243, « Re: STe simms ») : « STe's cannot normally have
    //    1 bank of 512k and one bank of 2048k » — SIMMFIX2 (Hoggan/Lodge, 1991) existe
    //    précisément pour ça.
    // Ce que chaque modèle produit dans NeoST (phystop $42E, mesuré) :
    //  · banque 1 calquée sur la banque 0 (Hatari, retenu) : TOS 1.62/2.06 → $400000,
    //    donc la config N'EST PAS reconnue, comme sur le vrai STE ; EmuTOS (sondage
    //    par banque, bios/memory.S) → $220000/$280000. Et un patch type SIMMFIX qui
    //    ne ferait que corriger phystop marche : banque 1 déclarée 2 Mo + puce 512 Ko
    //    se décode LINÉAIREMENT sur ses 512 premiers Ko (RAS/CAS entrelacés STE,
    //    mmuXlatSTE) — la RAM $200000-$27FFFF est utilisable.
    //  · banques indépendantes (bits 0-1 honorés, modèle [D] MAME stmmu.cpp:475-494 @ ce391499d37d,
    //    configure_ram, qui ne gère d'ailleurs pas 2176/2560) : TOS 1.62/2.06 reconnaîtraient 2,5 Mo d'emblée —
    //    contredit les deux sources ci-dessus (aucun besoin de SIMMFIX).
    // [B] Le circuit le confirme : ST-4081 rév. A (sha256 935c4dd9), feuille 18, RAM1 et RAM2 ne dépendent que des
    // adresses 17 à 21, de RS2 et de RS3 ; les bits 0-1 se relisent (vecteurs COMB.PRN) mais ne pilotent rien. Une banque 1
    // de 128 Ko annoncée à 2 Mo se répète donc tous les 128 Ko (mmuXlatSTE).
    const uint32_t mmuB1 = (machine == MachineType::St || machine == MachineType::MegaSt)
                               ? mmuConfSize(static_cast<uint8_t>(conf & 3))
                               : mmuB0;
    uint32_t ramB0, ramB1; ramBanks(ram.size(), ramB0, ramB1);

    // Trou de décodage MMU ([A] rapporté : Hatari stMemory.c:1047-1050 @ 36a8acf0) : la
    // combinaison bank0 = 128 Ko + bank1 = 2 Mo ne sélectionne AUCUNE puce sur
    // $40000-$7FFFF (« as seen on a real STF ») — lecture flottante, écriture perdue. Ne peut
    // se produire que sur ST/Mega ST (les STE calquent bank1 sur bank0).
    if (mmuB0 == BANK_128 && mmuB1 == BANK_2M
        && addr >= 0x40000 && addr < 0x80000) return -1;

    uint32_t bankStart, ramSz, mmuSz;
    if (addr < mmuB0)              { bankStart = 0;     ramSz = ramB0; mmuSz = mmuB0; }
    else if (addr < mmuB0 + mmuB1) { bankStart = ramB0; ramSz = ramB1; mmuSz = mmuB1; }
    else return -1;                              // au-delà de la config MMU → void
    if (ramSz == 0) return -1;                   // banque déclarée mais sans puce → void

    const uint32_t phys = (machineIsSte(machine) ? mmuXlatSTE(addr, ramSz, mmuSz)
                                                 : mmuXlatSTF(addr, ramSz, mmuSz)) + bankStart;
    return phys < ram.size() ? static_cast<int64_t>(phys) : -1;
}

// -----------------------------------------------------------------------------
//  Reconstruction du cache de décodage MMU (cf. Bus.hpp § Cache de décodage MMU).
//
//  POURQUOI la traduction est l'identité quand une banque est annoncée à sa taille
//  réelle — le raisonnement, pour que personne n'ait à le refaire :
//
//   · Banque 0, mmuB0 == ramB0 : bankStart = 0, et les deux remappages RAS/CAS se
//     réduisent au cas « ramSz == mmuSz », c'est-à-dire à `a & (ramSz-1)`. Comme
//     a < mmuB0 = ramSz, cela vaut `a`. Traduction = identité sur [0, ramB0).
//   · Banque 1, mmuB1 == ramB1 (et banque réellement peuplée) : même réduction,
//     `a & (ramB1-1)`, puis `+ bankStart` avec bankStart = ramB0 = mmuB0. Or
//     ramB1 <= ramB0 = mmuB0 et toutes les tailles sont des puissances de deux :
//     mmuB0 est donc un multiple de ramB1, et `a & (ramB1-1)` vaut `a - mmuB0`.
//     Le recollage redonne `a`. Identité étendue à [0, ramB0 + ramB1).
//
//  Dès qu'une banque est SUR-déclarée (ce que font les tests de RAM en réglant
//  $FF8001 au maximum) ou vide alors que la config l'annonce, l'égalité tombe et on
//  laisse mmuTranslate faire le décodage complet — la limite est alors réduite à la
//  banque 0, voire à zéro. Aucun comportement n'est perdu, seul le raccourci l'est.
// -----------------------------------------------------------------------------
void Bus::rebuildMmuCache(uint8_t conf) const {
    mmuCacheConf_    = conf;
    mmuCacheRam_     = ram.size();
    mmuCacheMachine_ = machine;         // cf. clé de revalidation (Bus.hpp)
    mmuFastLimit_ = 0;
    cpuFastLimit_ = 0;                  // raccourci CPU (cf. cpuFastLimit)

    const uint32_t mmuB0 = mmuBank0Size(conf, machine);
    // [A] rapporté : C. Zietz, cité à Atari-Forum p299780 (t=30241, 2016) : la MMU IMP ignore la configuration de la
    // banque 1 et lui applique celle de la banque 0. Des ST en portaient aussi une : non modélisé, cf. TODO.
    // Même règle que mmuTranslate : seuls ST / Mega ST utilisent les bits 0-1 pour
    // la banque 1 ; les STE (MMU « IMP ») calquent la banque 1 sur la banque 0.
    const uint32_t mmuB1 = (machine == MachineType::St || machine == MachineType::MegaSt)
                               ? mmuConfSize(static_cast<uint8_t>(conf & 3))
                               : mmuB0;
    uint32_t ramB0, ramB1; ramBanks(ram.size(), ramB0, ramB1);

    if (mmuB0 != ramB0 || ramB0 == 0) return;          // banque 0 non identitaire
    uint64_t lim = ramB0;
    if (mmuB1 == ramB1 && ramB1 != 0) lim += ramB1;     // banque 1 aussi
    lim = std::min<uint64_t>(lim, ram.size());
    mmuFastLimit_ = static_cast<uint32_t>(std::min<uint64_t>(lim, 0x400000u));
    cpuFastLimit_ = mmuFastLimit_ & fastMask_;    // carte de chaleur attachée : 0, chemin lent

    // Garde-fou de développement : le raccourci DOIT rendre exactement ce que rend
    // le décodage complet, aux bornes comme au milieu. Une divergence ici serait une
    // corruption mémoire silencieuse — on la fait échouer bruyamment en debug.
#ifndef NDEBUG
    if (mmuFastLimit_ > 0) {
        const uint32_t probes[] = { 0u, ramB0 - 1u, ramB0, mmuFastLimit_ - 1u,
                                    mmuFastLimit_ / 2u };
        for (uint32_t p : probes)
            if (p < mmuFastLimit_) assert(mmuTranslate(p) == static_cast<int64_t>(p)
                                          && "cache MMU incohérent avec mmuTranslate");
    }
#endif
}

// Pointeur hôte contigu dans ram[] pour [addr, addr+len) — cf. Bus.hpp. On traduit
// le premier et le dernier octet : la plage n'est utilisable que si elle reste dans
// la MÊME puce sans aliasing (octets physiques consécutifs), ce qui est le cas des
// tampons normaux d'un programme. Tout le reste (banque vide, repli MMU, hors RAM)
// renvoie nullptr → l'appelant retombe sur un accès octet par octet / une erreur.
uint8_t* Bus::hostRamPtr(uint32_t addr, uint32_t len) {
    addr = normalizeAddress(addr);
    if (len == 0) len = 1;
    if (wide32() && addr >= kTtRamBase) {
        const uint32_t off = addr - kTtRamBase;
        return off < ttRam.size() && len <= ttRam.size() - off ? ttRam.data() + off : nullptr;
    }
    const uint32_t limit = stRamWindowEnd();
    if (addr >= limit || len > limit - addr) return nullptr;
    const int64_t p0 = mmuTranslate(addr);
    const int64_t p1 = mmuTranslate(addr + len - 1);
    if (p0 < 0 || p1 < 0) return nullptr;
    if (p1 - p0 != int64_t(len) - 1) return nullptr;          // non contigu (aliasing)
    if (static_cast<std::size_t>(p0) + len > ram.size()) return nullptr;
    return &ram[static_cast<std::size_t>(p0)];
}

// -----------------------------------------------------------------------------
//  Carte de chaleur (core/HeatMap.hpp). Tout ce qui suit n'est appelé QUE carte
//  attachée : ni wait state, ni sync, ni lecture à effet de bord, ni cpuDb, ni
//  ioAccessWidth_ — la trajectoire de la machine ne dépend pas de la carte.
// -----------------------------------------------------------------------------
void Bus::setHeatSink(HeatMap* h) {
    heat_ = h;
    fastMask_ = h ? 0u : 0xFFFFFFFFu;
    // Clés de revalidation périmées : le prochain cpuFastLimit() reconstruit tout,
    // rebuildMmuCache recopiant alors la même règle.
    cpuFastLimit_ = mmuFastLimit_ & fastMask_;
}

// Décodage du point de vue d'un accès CPU, dans le MÊME ordre que read8Slow et
// write8Slow pour les zones indexées. Une écriture en ROM ou dans les E/S (qui
// faute ou non) garde sa région : elle est enregistrée à l'adresse visée.
bool Bus::heatLocate(uint32_t addr, bool write, HeatMap::Region& r, uint32_t& off) const {
    addr = normalizeAddress(addr);
    if (wide32() && addr >= kTtRamBase) {
        off = addr - kTtRamBase;
        r = HeatMap::Region::TtRam;
        return off < ttRam.size();
    }
    // $0-$7 : la GLUE sert la ROM aux lectures (cf. read8Slow) ; une écriture vise la RAM.
    if (!write && addr < 8 && addr < rom.size()) { r = HeatMap::Region::Rom; off = addr; return true; }
    if (addr < stRamWindowEnd()) {
        const int64_t phys = mmuTranslate(addr);   // un miroir MMU allume la cellule physique
        if (phys < 0) return false;                // banque vide : aucune cellule
        r = HeatMap::Region::StRam; off = static_cast<uint32_t>(phys);
        return true;
    }
    if (addr - romBase < romWindowSize()) { r = HeatMap::Region::Rom; off = addr - romBase; return true; }
    uint32_t port;
    if (cartPortSelect(addr, port)) { r = HeatMap::Region::Cart; off = port - stmap::CART_BASE; return true; }
    if (addr >= stmap::MMIO_BASE && addr <= 0xFFFFFFu) {
        r = HeatMap::Region::Io; off = addr - stmap::MMIO_BASE; return true;
    }
    if (falconIdeSelect(addr)) { r = HeatMap::Region::Ide; off = addr - 0xF00000u; return true; }
    return false;                                  // trou : ignoré dans ce lot
}

void Bus::heatNoteAccess(uint32_t addr, unsigned n, bool write, bool count) {
    if (!heat_) return;
    HeatMap::Region r; uint32_t off;
    if (!heatLocate(addr, write, r, off)) return;
    if (blitterMasterAccess) { heat_->note(HeatMap::Master, r, off, n, 0, HeatMap::Source::Blitter, count); return; }
    if (heatHostActor)       { heat_->note(HeatMap::Master, r, off, n, 0, HeatMap::Source::Host, count); return; }
    // Sans CPU branché (Bus seul des tests), l'accès est une donnée CPU sans PC.
    uint32_t pc = 0;
    const Cpu68k::HeatAccess kind = cpu ? cpu->heatAccess(pc) : Cpu68k::HeatAccess::Data;
    switch (kind) {
        case Cpu68k::HeatAccess::Fetch:   return;   // prélecture : vue en Exec à la retraite
        case Cpu68k::HeatAccess::Outside:           // hors instruction : l'hôte (sonde, dump…)
            heat_->note(HeatMap::Master, r, off, n, 0, HeatMap::Source::Host, count);
            return;
        case Cpu68k::HeatAccess::Data:
            heat_->note(write ? HeatMap::Write : HeatMap::Read, r, off, n, pc, HeatMap::Source::None, count);
            return;
    }
}

void Bus::heatNoteExec(uint32_t pc, uint32_t len) {
    if (!heat_) return;
    HeatMap::Region r; uint32_t off;
    if (heatLocate(pc, false, r, off)) heat_->note(HeatMap::Exec, r, off, len);
}

void Bus::heatNoteRamCycle(uint32_t addr, unsigned n, bool write, HeatMap::Source src, bool count) {
    (void)write;   // Master ne distingue pas le sens dans ce lot
    if (!heat_) return;
    const int64_t phys = mmuTranslate(addr & ramCycleMask());
    if (phys < 0) return;
    heat_->note(HeatMap::Master, HeatMap::Region::StRam, static_cast<uint32_t>(phys), n, 0, src, count);
}

void Bus::heatNoteHostRange(uint32_t addr, uint32_t len, bool write, HeatMap::Source src) {
    (void)write;
    if (!heat_ || len == 0) return;
    addr = normalizeAddress(addr);
    // Même décodage que hostRamPtr : la plage est contiguë dans une seule RAM.
    if (wide32() && addr >= kTtRamBase) {
        heat_->note(HeatMap::Master, HeatMap::Region::TtRam, addr - kTtRamBase, len, 0, src);
        return;
    }
    if (addr >= stRamWindowEnd()) return;
    const int64_t phys = mmuTranslate(addr);
    if (phys >= 0)
        heat_->note(HeatMap::Master, HeatMap::Region::StRam, static_cast<uint32_t>(phys), len, 0, src);
}

// -----------------------------------------------------------------------------
//  Lecture / écriture 8 bits — point d'aiguillage central du bus.
// -----------------------------------------------------------------------------
// Décodage COMPLET. Le cas ultra-majoritaire (RAM ordinaire) est traité en ligne
// par Bus::read8 dans l'en-tête ; on arrive ici pour tout le reste — et aussi pour
// la RAM quand la config MMU n'est pas en traduction identité.
// Registres du CPLD DFB1 révision 5, port 16 bits dont D7..0 sont câblées.
// Une lecture mot à $F1DFB0 reçoit la version sur l'octet de poids faible.
uint8_t Bus::dfbReadRegister(uint32_t addr) const {
    if (!(addr & 1)) return 0xFF;
    switch (addr & 14u) {
    case 0: return 1;
    case 2: return dfbControl_;
    case 6: return uint8_t(dfbSpiControl_ | (cpu && cpu->busClockNow() < dfbSpiDone_ ? 0x80 : 0));
    default: return 0xFF; // MISO libre (aucun périphérique SPI)
    }
}
uint8_t Bus::read8Slow(uint32_t addr) {
    addr = normalizeAddress(addr);
    // Carte de chaleur : seul site de la note côté lecture (CPU, blitter, hôte) —
    // attachée, elle ferme les raccourcis inline et tout arrive ici. Un accès mot
    // ou long y arrive octet par octet (read16Slow, read32) : les deux octets
    // datent leur cellule, seul celui qui l'ouvre la compte — le premier octet de
    // l'accès compte toujours (mot ou long désaligné du 68030, heatFirst_).
    if (heat_) heatNoteAccess(addr, 1, false, heatCounts(addr));
    if (novaMemorySelect(addr)) return nova_.readMemory(addr - novaMemoryBase());
    if (novaIoSelect(addr)) return nova_.readPort(novaIoOffset(addr), cpu ? cpu->busClockNow() : 0);
    if (wide32() && addr >= kTtRamBase) {
        const uint32_t off = addr - kTtRamBase;
        return off < ttRam.size() ? ttRam[off] : 0xFF;
    }

    // Vecteurs reset $0-$7 : la GLUE sélectionne la ROM pour TOUTE lecture CPU de
    // ces 8 octets, pas seulement le temps du reset ; la RAM n'y est jamais choisie.
    // [B] STE : ST-4081 feuille 2 (ST4081S.PDF, sha256 935c4dd9), « Reset Vector », porte P2015 : lecture CPU en
    //     superviseur, hors DMA, A15-A3 nuls ; elle abaisse /ROM2 (P2044), et P2004 écarte alors la RAM.
    // [B] ST : Atari ST Hardware Specification du 7 janvier 1986 § 8 p. 25
    // (93b1670a…) et 520/1040ST Field Service Manual C026118-002 rév. B
    // p. PDF 13 (2bb10c3c…) : les quatre mots sont en ROM, la RAM commence
    // à $8. Ces plans décrivent la vue CPU, pas les cycles des maîtres DMA.
    // [D] Hatari cpu/memory.c @ f0736b24 lit au contraire la copie RAM (SysMem_*get)
    //     — écrasable par un alias MMU (banque sur-déclarée qui replie $20000 sur $0)
    //     ou par un DMA : ce que lisait le CPU divergeait alors de la ROM.
    // Le mode utilisateur faute avant d'arriver ici ($0-$7FF, busFaultNSlow). La
    // copie RAM (seedResetVectors) reste ce que lisent la vidéo et les DMA.
    if (addr < 8 && addr < rom.size()) return rom[addr];

    // Espace RAM ($0-$3FFFFF) : décodé par le MMU (banques + aliasing).
    if (addr < stRamWindowEnd()) return ramSpaceRead8(addr);

    // ROM TOS. La fenêtre décodée dépasse le fichier (1 Mo à $E00000, cf.
    // romWindowSize) : au-delà du TOS chargé on lit 0, comme le tampon ROM
    // d'Hatari (memory.c) — PAS de bus error dans la fenêtre.
    // [F] Bus ouvert : trois conventions coexistent selon la zone, faute de source
    //     primaire sur la valeur d'un bus de données que rien ne pilote — $00 ici
    //     (tampon ROM d'Hatari), dernier mot transité dans une banque RAM vide
    //     (ramSpaceRead8, relevé sur STF), $FF sur le port cartouche vide et les
    //     octets pairs du MFP (Hatari IoMem_BusErrorEven*). MAME atarist.cpp @
    //     ce391499d37d (`unmap_value_high`) rend $FF partout. Tranché par : lecture
    //     sur un vrai STE de $E40000 (/ROM1 sans puce), d'une banque MMU vide et du
    //     port cartouche nu.
    if (addr >= romBase && addr < romBase + romWindowSize()) {
        if (addr >= romBase + rom.size()) NEOST_F("bus.open_bus_rom_a");
        return addr < romBase + rom.size() ? rom[addr - romBase] : 0x00;
    }

    // Port cartouche : $FA0000-$FBFFFF, ou $D80000-$DFFFFF sur un STE dont le bit
    // « gamecart » est posé (cf. cartPortSelect). Tout ce qui s'y branche ne voit
    // que /ROM4, /ROM3 et A1-A15 : il reçoit l'adresse canonique `port`, quelle que
    // soit la fenêtre. Bit posé, $FA0000 n'est plus le port et tombe dans le trou
    // final : ni octet de cartouche ni effet de bord pour une lecture de l'hôte.
    uint32_t port;
    if (cartPortSelect(addr, port)) {
        // Carte réseau NE2000 sur le port cartouche (EtherNEC — extension NeoST) :
        // les lectures du port encodent les accès registre (cf. Ne2000.hpp).
        // Décodée AVANT la ROM cartouche ; les deux sont mutuellement exclusives
        // (Machine::enableEtherNec refuse si une cartouche est montée).
        // NetUSBee : l'ISP1160 partage la fenêtre. Il est décodé D'ABORD (effets de
        // bord une fois par accès CPU : octet pair d'un mot, ou accès octet), puis la
        // NE2000 voit l'accès à son tour : $FA0000 est une LECTURE du CR,
        // sans effet sur sa valeur. [C] FreeMiNT 098f002a isp116x.h ; cf. Isp1160.hpp.
        bool ispHit = false;
        uint8_t ispVal = 0xFF;
        const bool cartFirst = ioAccessWidth_ < 2 || (addr & 1) == 0;   // 1er octet du cycle bus
        if (isp1160) ispHit = isp1160->cartRead(port, ispVal, cartFirst);
        if (ne2000) {
            uint8_t v;
            // [B] NetUSBee program_spec.txt (archive 11/2007), Network Data Reads :
            // A15=0, la RTL8019 pilote D8-D15. Le latch LSB USB ne pilote pas
            // les données ; son accès fantôme ne doit pas masquer le CR par $FF.
            // Un mot = UN cycle /ROM : l'effet de bord ne joue qu'au 1er octet, l'octet
            // impair rend $FF (D0-D7 non pilotés) — cf. Ne2000::cartRead.
            if (ne2000->cartRead(port, v, cartFirst)) return v;
        }
        if (ispHit) return ispVal;

        // Périphériques abonnés au port cartouche (clés de protection…) : /ROM3 pour
        // $FBxxxx, /ROM4 pour $FAxxxx. Le premier qui pilote D0-D15 répond ; les autres
        // voient tout de même le cycle (une clé Notator écoute /ROM4 sans y répondre).
        if (!cartDevices.empty()) {
            const bool rom3 = port >= 0xFB0000u;
            bool hit = false; uint8_t out = 0xFF;
            for (CartDevice* d : cartDevices) {
                uint8_t v;
                const bool h = rom3 ? d->rom3Read(port, cartFirst, v) : d->rom4Read(port, cartFirst, v);
                if (h && !hit) { hit = true; out = v; }
            }
            if (hit) return out;
        }

        // ROM de cartouche montée : le TOS lit le magic à $FA0000 et amorce
        // (diagnostic/applicative). Relogée, chaque fenêtre de 64 Ko est répétée
        // sur les 256 Ko de sa sélection (A1-A15 seulement).
        if (port - stmap::CART_BASE < cart.size()) return cart[port - stmap::CART_BASE];
        // Port vide : rien ne pilote le bus, le magic ne correspond pas → boot normal.
        NEOST_F("bus.open_bus_cart_b");
        return 0xFF;
    }

    // Espace matériel.
    if (addr >= stmap::MMIO_BASE)
        return mmioRead8(addr);

    // STE /ROM5, /ROM6 et /ROMP : sélection décodée, DTACK, mais aucune puce ne pilote
    // le bus de données → bus ouvert, comme une banque RAM vide ci-dessus.
    if (steRomSelectVoid(addr)) {
        NEOST_F("bus.open_bus_ste_rom56_d");
        if (ioAccessWidth_ >= 2) return uint8_t((addr & 1) ? cpuDb : cpuDb >> 8);
        return uint8_t(cpuDb);
    }

    if (dfbRegister(addr)) return dfbReadRegister(addr);
    if (falconIdeSelect(addr)) return falconIde->ideRead8(addr);

    // Trou ($400000-$F9FFFF hors sélections, $FF0000-$FF7FFF, $FA0000-$FBFFFF d'une
    // cartouche STE relogée) : le CPU et le blitter y prennent une bus error
    // (busFault) avant d'arriver ici. Une lecture de l'hôte rend $FF, sans dispatch,
    // comme peek8.
    return 0xFF;
}

void Bus::noteRasterWrite(uint32_t addr) { shifter->noteRamWrite(addr); }

void Bus::write8Slow(uint32_t addr, uint8_t v) {
    addr = normalizeAddress(addr);
    if (heat_) heatNoteAccess(addr, 1, true, heatCounts(addr));   // cf. read8Slow
    if (novaMemorySelect(addr)) { nova_.writeMemory(addr - novaMemoryBase(), v); return; }
    if (novaIoSelect(addr)) { nova_.writePort(novaIoOffset(addr), v); return; }
    if (wide32() && addr >= kTtRamBase) {
        const uint32_t off = addr - kTtRamBase;
        if (off < ttRam.size()) ttRam[off] = v;
        return;
    }

    // Espace RAM ($0-$3FFFFF) : décodé par le MMU (banques + aliasing). Une banque
    // déclarée mais sans puce absorbe l'écriture dans le vide.
    if (addr < stRamWindowEnd()) {
        const int64_t phys = mmuTranslate(addr);
        if (phys >= 0) { ram[static_cast<std::size_t>(phys)] = v; return; }
        // Écriture perdue hors de la RAM posée, par une instruction en RAM : retenue
        // pour le frontend (cf. lastVoidWrite). Le TOS (sondage des banques au boot,
        // bombes dessinées par un pointeur d'écran égaré) écrit depuis la ROM : écarté.
        // Chemin lent, banques vides seulement.
        const uint32_t pc = cpu ? (cpu->pc() & stmap::ADDR_MASK) : 0xFFFFFFu;
        if (pc < 0x400000u) {
            lastVoidWrite_ = addr;
            lastVoidWritePc_ = pc;
            ++voidWriteCount_;
        }
        return;
    }
    if (addr >= stmap::MMIO_BASE) {
        mmioWrite8(addr, v);
        return;
    }
    if (dfbRegister(addr)) {
        if ((addr & 15u) == 3) dfbControl_ = v;
        if ((addr & 15u) == 7) dfbSpiControl_ = v & 3;
        if ((addr & 15u) == 5 && cpu)
            dfbSpiDone_ = cpu->busClockNow() + ((dfbSpiControl_ & 2) ? 272 : ((falconBusControl_ & 1) ? 9 : 17));
        return;
    }
    if (falconIdeSelect(addr)) { falconIde->ideWrite8(addr, v); return; }
    // Écriture en ROM ou trou d'adressage : ignorée (lecture seule).
}

// -----------------------------------------------------------------------------
//  Carte de bus error de l'espace IO — port fidèle de Hatari (ioMem.c + tables
//  ioMemTabST.c / ioMemTabSTE.c). Principe : TOUT $FF8000-$FFFFFF faute par
//  défaut, puis on déclare « non fautifs » (registre câblé OU zone « void »
//  silencieuse) exactement les octets listés par la table du modèle. Un word/
//  long ne faute que si TOUS ses octets sont fautifs (cf. busFaultN), ce qui
//  reproduit le fait que `move.w $FF8204` marche mais `move.b $FF8204` faute.
// -----------------------------------------------------------------------------
namespace {
    struct IoSpan { uint32_t addr; uint32_t span; };

    // Octets NON fautifs communs à toutes les machines (registres réellement
    // décodés). Le blitter ($FF8A00-$FF8A3F) est ABSENT de ces tables communes
    // parce qu'il dépend du MODÈLE : il n'est dé-fauté que si `machineHasBlitter`
    // (cf. plus bas, `clear(0xFF8A00, 0x40)`) — sur une machine sans blitter la
    // plage faute, et EmuTOS en conclut « pas de blitter » puis bascule sur le VDI
    // logiciel. Idem le son DMA, ajouté seulement si le modèle le possède.
    // -- Modèle ST / Mega ST (table IoMemTabST) ------------------------------
    const IoSpan ST_OK[] = {
        {0xFF8001,1},                                            // config MMU
        {0xFF8201,1},{0xFF8203,1},{0xFF8205,1},{0xFF8207,1},     // base/compteur vidéo
        {0xFF8209,1},{0xFF820A,1},{0xFF820B,1},{0xFF820D,1},     // sync + void
        {0xFF8240,32},                                           // palette 0-15 (16 mots)
        {0xFF8260,1},{0xFF8261,1},{0xFF8262,30},                 // résolution + void →$FF827F
        {0xFF8604,2},{0xFF8606,2},{0xFF8609,1},{0xFF860B,1},{0xFF860D,1}, // FDC/DMA
        {0xFF8800,4},                                            // PSG (mirroir ajouté plus bas)
    };
    // -- Modèle STE / Mega STE (table IoMemTabSTE) ---------------------------
    const IoSpan STE_OK[] = {
        {0xFF8000,16},                                           // config + void $FF8000-$FF800F
        {0xFF8200,16},                                           // base/compteur/sync vidéo (void inclus)
        {0xFF8240,64},                                           // palette + rés. + scroll fin →$FF827F
        {0xFF8604,12},                                           // FDC/DMA $FF8604-$FF860F (void inclus)
        {0xFF8800,4},                                            // PSG
        {0xFF9000,2},                                            // void
        {0xFF9200,4},{0xFF9211,1},{0xFF9213,1},{0xFF9215,1},     // joypad/lightpen STE
        {0xFF9217,1},{0xFF9220,4},
    };
}

void Bus::buildIoFault() const {
    ioFault_.assign(0x8000, 1);                  // défaut : tout faute (Hatari SetBusErrorRegion)
    auto clear = [&](uint32_t a, uint32_t span) {
        for (uint32_t i = 0; i < span; ++i) {
            const uint32_t addr = a + i;
            if (addr >= stmap::MMIO_BASE && addr <= 0xFFFFFF)
                ioFault_[addr - stmap::MMIO_BASE] = 0;
        }
    };
    if (machine == MachineType::Falcon) {
        // [A] Lectures sur Falcon, tests/buserror/results/fal_{n,c}_{b,w}.txt
        // (archive Hatari @ 36a8acf0). Les bornes de fin des relevés sont exclues.
        // [D] Écritures : même décodage dans la netlist du COMBEL (docs/COMBEL_NETLIST.md @ v0.1), qui redonne
        //     par ailleurs ces relevés à l'octet près dans les deux modes de bus. Seule exception :
        //     l'octet impair des ACIA (cf. busFaultNSlow).
        const bool compat = !(falconBusControl_ & 0x20);
        if (compat) {
            clear(0xFF8000, 0x400); clear(0xFF8560, 1); clear(0xFF8564, 1);
            clear(0xFF8800, 0x114); clear(0xFF8960, 16);
            clear(0xFF8C00, 0x100); clear(0xFF9000, 0x1000);
            clear(0xFFC020, 2); clear(0xFFD020, 1);
            clear(0xFFD420, 1); clear(0xFFD425, 1);
        } else {
            clear(0xFF8000, 2); clear(0xFF8006, 2); clear(0xFF800C, 2);
            clear(0xFF8200, 0xC4); clear(0xFF8800, 4);
            clear(0xFF8900, 0x14); clear(0xFF8960, 4); clear(0xFF8C80, 8);
            clear(0xFF9200, 4); clear(0xFF9210, 8); clear(0xFF9220, 4);
            clear(0xFF9800, 0x400);
        }
        clear(0xFF8604, 12); clear(0xFF8920, 6); clear(0xFF8930, 20);
        // [A] Bit 3 de $FF8007 : le blitter ne répond plus et EmuTOS s'arrête (czietz, Atari-Forum p484169).
        // [D] Le COMBEL ne rend alors pas DSACK et le chien de garde finit le cycle (docs/COMBEL_NETLIST.md @ v0.1).
        if (!(falconBusControl_ & 0x08)) clear(0xFF8A00, 0x40);
        clear(0xFFA200, 8); clear(0xFFFA00, 0x30);
        clear(0xFFFC00, 8); clear(0xFFFF82, 2);
        ioFaultMachine_ = machine;
        ioFaultBuilt_ = true;
        return;
    }
    if (machine == MachineType::Tt) {
        // [A] buserr_b.s et buserr_w.s, résultats d’un TT TOS 3.06 conservés
        // dans Hatari 36a8acf0, tests/buserror/results/tt_{b,w}.txt.
        // Les fins des plages du relevé sont exclusives. [F] Le même décodage
        // sert aux écritures tant qu’un relevé de ces cycles ne les distingue pas.
        clear(0xFF8000, 2); clear(0xFF8200, 16);
        clear(0xFF8240, 64); clear(0xFF8400, 512);
        clear(0xFF8608, 8); clear(0xFF8700, 32); clear(0xFF8780, 16);
        for (uint32_t a = 0xFF8800; a <= 0xFF88FE; a += 2) clear(a, 1);
        clear(0xFF8900, 0x14); clear(0xFF8920, 32);
        clear(0xFF8961, 1); clear(0xFF8963, 1);
        clear(0xFF8C00, 32); clear(0xFF8C80, 16);
        for (uint32_t a = 0xFF8E01; a <= 0xFF8E0F; a += 2) clear(a, 1);
        clear(0xFF9000, 2); clear(0xFF9200, 2);
        for (uint32_t a = 0xFFFA81; a <= 0xFFFABF; a += 2) clear(a, 1);
        for (uint32_t a = 0xFFFC00; a <= 0xFFFC0E; a += 2) clear(a, 1);
    } else if (machineIsSte(machine)) {
        for (const auto& s : STE_OK) clear(s.addr, s.span);
    } else {
        for (const auto& s : ST_OK) clear(s.addr, s.span);
    }

    // Son DMA STE ($FF8900-$FF893F) : présent uniquement STE / Mega STE.
    if (machineHasDmaSound(machine) && machine != MachineType::Tt) clear(0xFF8900, 0x40);

    // Blitter ($FF8A00-$FF8A3F) : présent sur Mega ST / STE / Mega STE → ses
    // registres répondent (pas de bus error). Sur STF d'origine, la zone reste
    // fautive (EmuTOS en conclut « pas de blitter » → VDI logiciel).
    if (machineHasBlitter(machine)) clear(0xFF8A00, 0x40);

    // MFP 68901 : registres aux adresses IMPAIRES uniquement ($FFFA01-$FFFA3F) ;
    // les octets pairs fautent. RS232 et octets « void » inclus (tous impairs).
    for (uint32_t a = 0xFFFA01; a <= 0xFFFA3F; a += 2) clear(a, 1);

    // ACIA clavier/MIDI + RTC + zone void contiguë : $FFFC00-$FFFDFF non fautif.
    if (!machineHas68030(machine)) {
        clear(0xFFFC00, 0x200);
        // PSG : miroir matériel des 4 registres sur tout $FF8800-$FF88FF (Hatari).
        clear(0xFF8800, 0x100);
    }

    // Différences de chipset selon le modèle (Hatari IoMem_FixVoidAccess*).
    if (machine == MachineType::St) {            // chipset Ricoh : 2 octets « void »
        clear(0xFF820F, 1); clear(0xFF860F, 1);
    } else if (machine == MachineType::MegaSt) { // chipset IMP : plus de zones void
        const uint32_t voidAddr[] = {0xFF8000,0xFF8200,0xFF8202,0xFF8204,0xFF8206,
                                     0xFF8208,0xFF820C,0xFF8608,0xFF860A,0xFF860C};
        for (uint32_t a : voidAddr) clear(a, 1);
        clear(0xFF8002, 0x0C);                   // $FF8002-$FF800D void
        // Carte SFP004 (68881 à 16 MHz) : [B] feuille SFP004, 1988, p. PDF 9 ; adresse [C] EmuTOS 192 Ko $FC0310 et
        // TOS 2.06 US $E004C0, qui sondent $FFFA40 depuis un 68000. Sans la carte, la sonde faute.
        if (fpu.present) clear(Fpu::BASE, Fpu::END - Fpu::BASE);
    } else if (machine == MachineType::MegaSte) {
        // SCU MegaSTE (comme TT) : registres aux adresses IMPAIRES uniquement
        // ($FF8E01/03/…/0F) — même câblage que le MFP plus bas ; les octets PAIRS
        // $FF8E02-$FF8E0E ne sont pas décodés → bus error (cf. Hatari ioMem.c).
        for (uint32_t a = 0xFF8E01; a <= 0xFF8E0F; a += 2) clear(a, 1);
        clear(0xFF8E20, 0x04);                   // cache/CPU control
        clear(0xFF8C80, 0x08);                   // SCC série Z85C30
        clear(0xFF860E, 0x02);                   // mode densité DD/HD
        // MC68881 optionnel : ses CIR ($FFFA40-$FFFA5F) ne répondent que si le
        // socket est peuplé — sinon bus error et la sonde conclut « not found ».
        if (fpu.present) clear(Fpu::BASE, Fpu::END - Fpu::BASE);
    }

    ioFaultMachine_ = machine;
    ioFaultBuilt_   = true;
}

bool Bus::busFault(uint32_t addr) const {
    addr = normalizeAddress(addr);
    if (novaMemorySelect(addr) || novaIoSelect(addr)) return false;
    if (wide32() && addr >= kTtRamBase) {
        const uint32_t off = addr - kTtRamBase;
        return off >= ttRam.size();
    }

    // RAM ($0-$3FFFFF) : décodée par le MMU ; jamais de bus error (banque vide → 0).
    // [D] Falcon en mode de bus STE ($FF8007 bit 5 à 0) : le COMBEL acquitte tout l'espace de la RAM, même
    //     au-delà de celle qui est posée (netlist, docs/COMBEL_NETLIST.md @ v0.1). [F] Valeur lue : $FF.
    if (addr < stRamWindowEnd())
        return machineHas68030(machine) && addr >= ram.size() &&
               (machine != MachineType::Falcon || (falconBusControl_ & 0x20));

    // ROM TOS : jamais de bus error sur TOUTE la fenêtre décodée (1 Mo à $E00000,
    // 192 Ko à $FC0000 — cf. romWindowSize), pas seulement la taille du fichier.
    if (addr >= romBase && addr < romBase + romWindowSize()) return false;

    // Port cartouche ($FA0000-$FBFFFF) : banque ROM sur le vrai matériel ; lit $FF
    // si rien n'est branché → jamais de bus error (le TOS y lit le magic au reset).
    // STE avec « gamecart » : la fenêtre a déménagé en $D80000 ; $FA0000-$FBFFFF
    // n'est plus sélectionné et tombe dans le trou final (cf. cartPortSelect).
    uint32_t port;
    if (cartPortSelect(addr, port)) return false;

    // Espace IO ($FF8000-$FFFFFF) : carte octet par octet (cf. buildIoFault).
    if (addr >= stmap::MMIO_BASE) {
        if (!ioFaultBuilt_ || ioFaultMachine_ != machine) buildIoFault();
        return ioFault_[addr - stmap::MMIO_BASE] != 0;
    }

    // STE : /ROM6 et /ROMP décodés sans puce (cf. steRomSelectVoid) → DTACK, pas
    // de bus error en lecture ; l'écriture faute à l'étage 1 de busFaultNSlow.
    if (steRomSelectVoid(addr)) return false;

    // Falcon : port IDE $F00000-$F0003F, routé seulement quand un contrôleur est posé
    // (falconIde) — sans lui la plage fait une bus error, comme aujourd'hui.
    // [B] Atari Falcon030 Service Guide C303062-001 § 2.1.5.5 : chip selects HIDECS0/1.
    // [D] Adresses : Hatari src/ide.c:121-150 @ a03cd7c3.
    if (dfbRegister(addr) || falconIdeSelect(addr)) return false;

    // Tout le reste — trous $400000-$F9FFFF (RAM absente, ROM cartouche basse,
    // IDE, VME...) et $FF0000-$FF7FFF (sous l'espace IO) — n'est décodé par aucun
    // circuit → bus error sur le vrai ST (Hatari BusErrMem_bank).
    // [B] STe Field Service Manual rév. A § 2.5, p. 7 : BERR si rien ne répond « within 64 cycles
    // of the 8 MHz clock ». C'est notamment
    // ce que sondent les cartouches de diagnostic pour valider la gestion d'erreur.
    return true;
}

bool Bus::busSelfTest() {
    int pass = 0, fail = 0;
    auto chk = [&](const char* n, long got, long want) {
        if (got == want) { ++pass; }
        else { ++fail; neost::log::err("  FAIL %-30s got=%ld want=%ld\n", n, got, want); }
    };
    // Force le superviseur : sinon la branche user-mode de busFaultN fait fauter TOUT
    // l'espace IO ($0-$7FF + $FF8000+) et masque l'invariant whitelist qu'on teste.
    // SR restauré en sortie — le CPU continue de tourner après le self-test.
    const uint16_t savedSr = cpu ? cpu->sr() : 0;
    if (cpu) cpu->setSr(uint16_t(savedSr | 0x2000));

    // 1) RAM ($0-$3FFFFF) : jamais de faute (byte + long).
    chk("RAM byte", busFault(0x1000) ? 1 : 0, 0);
    chk("RAM long", busFaultN(0x1000, 4, false) ? 1 : 0, 0);
    // 2) Sous l'espace IO ($FF0000-$FF7FFF) : faute inconditionnelle (BusErrMem_bank).
    chk("sous-IO byte", busFault(0xFF7FFE) ? 1 : 0, 1);
    // 3) Un accès qui DÉMARRE hors IO ne se « sauve » pas en débordant dans l'IO
    //    (dispatch sur l'octet de départ) : long $FF7FFE faute malgré $FF8000-01 valides.
    chk("hors-IO ne se sauve pas", busFaultN(0xFF7FFE, 4, false) ? 1 : 0, 1);
    // 4) Palette $FF8240 whitelistée : lecture jamais fautive (byte + word).
    chk("palette byte", busFault(0xFF8240) ? 1 : 0, 0);
    chk("palette word", busFaultN(0xFF8240, 2, false) ? 1 : 0, 0);
    // 5) INVARIANT WHITELIST : chercher une frontière IO (octet fautif adjacent à un
    //    non-fautif) → un word qui la chevauche NE FAUTE PAS ; et un word tout-fautif FAUTE.
    bool mix = false, allf = false;
    for (uint32_t a = stmap::MMIO_BASE; a < 0xFFFFFE && !(mix && allf); a += 2) {
        const bool f0 = busFault(a), f1 = busFault(a + 1);
        if (f0 != f1 && !mix) { chk("word mixte ne faute pas", busFaultN(a, 2, false) ? 1 : 0, 0); mix = true; }
        if (f0 && f1 && !allf) { chk("word tout-fautif faute", busFaultN(a, 2, false) ? 1 : 0, 1); allf = true; }
    }
    chk("frontière whitelist trouvée", mix ? 1 : 0, 1);
    chk("word tout-fautif trouvé", allf ? 1 : 0, 1);
    // 6) Écritures TOUJOURS fautives : $0-$7 (miroir vecteurs) et port cartouche (ROM).
    chk("write $0 protégé", busFaultN(0, 2, true) ? 1 : 0, 1);
    chk("write cartouche protégé", busFaultN(stmap::CART_BASE, 2, true) ? 1 : 0, 1);
    // 7) STE, décodage ROM du GST MCU (ST4081S) : $FC0000 faute avec un TOS en
    //    $E00000 (cas IK+, fidèle), $EC0000 aussi ; /ROM6 et /ROMP répondent en
    //    lecture et fautent en écriture, /ROM5 aussi (netlist) ; gamecart déplace
    //    la cartouche.
    if (machine == MachineType::Ste && romBase == stmap::ROM_E00000) {
        chk("STE $FC000C faute", busFaultN(0xFC000C, 2, false) ? 1 : 0, 1);
        chk("STE $EC0000 faute", busFaultN(0xEC0000, 2, false) ? 1 : 0, 1);
        chk("STE $EBFFFE décodé", busFaultN(0xEBFFFE, 2, false) ? 1 : 0, 0);
        chk("STE /ROM6 lecture", busFaultN(0xD00000, 2, false) ? 1 : 0, 0);
        chk("STE /ROM6 écriture", busFaultN(0xD00000, 2, true) ? 1 : 0, 1);
        chk("STE /ROMP lecture", busFaultN(0xFE1FFE, 2, false) ? 1 : 0, 0);
        chk("STE fin /ROMP", busFaultN(0xFE2000, 2, false) ? 1 : 0, 1);
        chk("STE /ROM5 lecture", busFaultN(0xD7FFFE, 2, false) ? 1 : 0, 0);
        chk("STE fin /ROM5", busFaultN(0xD80000, 2, false) ? 1 : 0, 1);
        const bool savedGc = gameCart;
        gameCart = true;
        chk("gamecart : $FA0000 faute", busFaultN(0xFA0000, 2, false) ? 1 : 0, 1);
        chk("gamecart : /ROM4 en $D80000", busFaultN(0xD80000, 2, false) ? 1 : 0, 0);
        chk("gamecart : /ROM3 écriture", busFaultN(0xDC0000, 2, true) ? 1 : 0, 1);
        gameCart = savedGc;
    }

    if (cpu) cpu->setSr(savedSr);               // restaure le SR d'entrée
    neost::log::err("[bus-selftest] %d OK, %d FAIL\n", pass, fail);
    return fail == 0;
}

bool Bus::protectedBusCycle(uint32_t addr, bool write) const {
    addr = normalizeAddress(addr);
    // [D] Falcon, $FF8007 bit 5 à 0 : le COMBEL ne décode plus aucune erreur (netlist, docs/COMBEL_NETLIST.md @ v0.1),
    //     ni protection du superviseur, ni écriture en ROM. Seul reste le chien de garde.
    if (machine == MachineType::Falcon && !(falconBusControl_ & 0x20)) return false;
    // [B] Atari ST Hardware Specification, 7 janvier 1986 § 8 p. 25 :
    // écrire dans la plage $0-$7 ou dans la ROM provoque une erreur de bus.
    // 1) Écritures TOUJOURS fautives, même en superviseur (cf. Bus.hpp) : la ROM
    //    TOS et le port cartouche sont physiquement en lecture seule (Hatari
    //    ROMmem_*put → bus error — certains chargeurs s'en servent), et les 8
    //    premiers octets de RAM sont un miroir ROM des vecteurs reset (SysMem_*put :
    //    « write protected »).
    if (write) {
        if (addr < 0x8) return true;
        if (addr >= romBase && addr < romBase + romWindowSize()) return true;
        if (addr >= stmap::CART_BASE && addr < stmap::CART_END) return true;
        if (steRomSelectVoid(addr) || steCartWindow(addr)) return true;
    }

    // [B] Même § 8 : les 2 premiers Kio et les E/S exigent le mode
    // superviseur. STE Field Service Manual rév. A § 2.6 p. 7 (56336134…)
    // place aussi le début de la RAM ordinaire à $800. Sur 68030, FC2
    // décrit le cycle physique, même pour MOVES ou la recherche des descripteurs.
    if (addr < 0x800 || (addr >= stmap::MMIO_BASE && addr <= stmap::ADDR_MASK))
        return cpu && !(machineHas68030(machine) ? cpu->supervisorBusCycle() : cpu->supervisor());
    return false;
}

bool Bus::falconSilentWrite(uint32_t addr) const {
    return machine == MachineType::Falcon && !(falconBusControl_ & 0x20) &&
           normalizeAddress(addr) < stmap::VECTORS_END && cpu && !cpu->supervisorBusCycle();
}

bool Bus::busFaultNSlow(uint32_t addr, unsigned n, bool write) const {
    const uint32_t last = normalizeAddress(addr + n - 1);
    addr = normalizeAddress(addr);
    const bool tt = machine == MachineType::Tt;
    const bool wide = wide32();   // TT, ou Falcon à 68040 générique
    if (wide && (last < addr || last - addr != n - 1)) return true;

    if (protectedBusCycle(addr, write)) return true;
    if (write && falconSilentWrite(addr)) return true;   // absorbée par faultOrHalt, sans exception

    if (novaEnabled() && (novaMemorySelect(addr) || novaMemorySelect(last) ||
                          novaIoSelect(addr) || novaIoSelect(last))) return false;

    // 3) Banque sélectionnée par l'adresse de DÉPART (Hatari cpu/memory.c : le
    //    dispatch lget/wget choisit la banque sur le premier octet). Un accès qui
    //    démarre HORS de l'espace IO ne consulte jamais la whitelist ioMem, même
    //    s'il déborde dedans : `move.l $FF7FFE` faute inconditionnellement
    //    (BusErrMem_bank), il ne « sauve » pas ses octets $FF8000-01.
    if (addr < stmap::MMIO_BASE || (wide && addr >= kTtRamBase))
        return busFault(addr) || (machineHas68030(machine) && busFault(last));
    if (wide && last > stmap::ADDR_MASK) return true;

    // [A] Le DMA disquette du TT acquitte les mots $8604/$8606, même si
    // aucune de leurs voies ne répond à la lecture d’un octet isolé.
    if (tt && n >= 2 && (addr == 0xFF8604 || addr == 0xFF8606)) return false;

    // [A] Falcon en mode compatible : certaines voies acquittent seulement
    // la lecture octet ou la lecture mot (fal_c_b.txt et fal_c_w.txt, ci-dessus).
    if (machine == MachineType::Falcon && !(falconBusControl_ & 0x20) && n == 2) {
        if (addr == 0xFF8560 || addr == 0xFF8564) return true;
        if (addr >= 0xFFC020 && addr < 0xFFFA00)
            return addr != 0xFFD074 && addr != 0xFFD520 && addr != 0xFFD530;
    }

    // 4) Espace IO : carte par octet (whitelist ioMem) — un word/long ne faute
    //    que si TOUS ses octets fautent.
    // [D] Falcon, écriture d'octet à une adresse impaire d'ACIA : U62 ne baisse que /LDS (en lecture il
    //     baisse les deux), et le COMBEL ne sélectionne les 6850 que sur /UDS (docs/COMBEL_NETLIST.md @ v0.1).
    if (machine == MachineType::Falcon && write && n == 1 && (addr & 0xFFFFF9u) == 0xFFFC01u) return true;
    for (unsigned i = 0; i < n; ++i)
        if (!busFault(addr + i)) return false;
    // Registre ABSENT de ce modèle (et non accès interdit) : retenu pour le frontend
    // (cf. lastMissingIoFault), avec l'instruction fautive et le vecteur de bus error
    // EN VIGUEUR À CET INSTANT — celui que le 68000 va prendre. Un programme qui pose
    // son gestionnaire, sonde et remet le vecteur du TOS dans la même trame (Wings of
    // Death) laisse en fin de trame un vecteur trompeur. Chemin lent, espace IO seul.
    lastMissingIo_ = addr;
    lastMissingIoPc_ = cpu ? (cpu->pc() & stmap::ADDR_MASK) : 0;
    lastMissingIoVector_ = ram.size() > 11 ? ((uint32_t(ram[8]) << 24 | uint32_t(ram[9]) << 16 |
                                               uint32_t(ram[10]) << 8 | ram[11]) & stmap::ADDR_MASK) : 0;
    ++missingIoCount_;
    return true;
}

// -----------------------------------------------------------------------------
//  Cache externe 16 Ko du Mega STE — port fidèle de Hatari m68000.c
//  (MegaSTE_Cache_Addr_Cacheable / _Read / _Update / _Flush). Données pures :
//  la facturation des cycles est faite par le cœur Moira (cf. Cpu68k.cpp).
//  [A] Durées confirmées par le Mega STE de DarkLord, 16 MHz avec cache : 130 mesures BLITTIME (Atari-Forum p504508) à
//  0,06 % près, interruptions minimales (tools/run_blittime.py). Elles jugent les succès du flux d'instructions, pas les filtres.
//  [B] Équations d'Atari des PAL du Mega STE (archive.org, atari-hq-archive-1, TECHDOCS/MSTE/PALS ; des
//  coquilles, et aucun relevé de puce) :
//   · U12 (CCTL.DOC, sha256 be03e46e…), CAV : non cachés $A00000-$DFFFFF et $F00000-$FFFFFF ; mot écrit ou lu :
//     ligne remplie ; octet écrit : son octet, et sur MATCH. Elle ne connaît ni la taille de la RAM ni FC2 : une RAM absente
//     lue y serait cachée, et une ligne sous $800 déjà chargée y servirait un accès utilisateur. Filtres repris d'Hatari.
//   · U11 et U2 (SYSCTL.DOC, sha256 ccf64bcf… ; RSTBS.DOC, sha256 88e66a59…) : étiquettes effacées sur BGACK, RESET,
//     cache coupé ou BERR.
// -----------------------------------------------------------------------------
void Bus::megaSteCacheFlush() {
    std::memset(megaSteCache.valid, 0, sizeof megaSteCache.valid);
}

bool Bus::megaSteCacheable(uint32_t addr, int size, bool write, bool super) const {
    addr &= stmap::ADDR_MASK;                    // 68000 : 24 bits d'adresse
    // Un accès qui provoquerait une address/bus error n'est jamais caché.
    if (size == 2 && (addr & 1)) return false;   // mot sur adresse impaire
    if (addr < 0x4 && write) return false;       // écriture vecteurs reset (miroir ROM)
    if (addr < 0x800 && !super) return false;    // RAM système en mode utilisateur
    // RAM ST installée (< 4 Mo) : cachable en lecture comme en écriture.
    if (addr < ram.size() && addr < 0x400000) return true;
    // ROM TOS (fenêtre décodée complète) : cachable en LECTURE seulement
    // (écrire fauterait) — Hatari cache tout $E00000-$F00000.
    if (addr >= romBase && addr < romBase + romWindowSize() && !write) return true;
    // IO, cartouche, trous : jamais cachés.
    return false;
}

bool Bus::megaSteCacheRead(uint32_t addr, int size, uint16_t& val, bool super) {
    addr &= stmap::ADDR_MASK;
    if (!megaSteCacheable(addr, size, /*write=*/false, super)) return false;
    const uint16_t line = (addr >> 1) & 0x1FFF;          // bits 1-13
    const uint16_t tag  = (addr >> 14) & 0x3FF;          // bits 14-23
    if (!megaSteCache.valid[line] || megaSteCache.tag[line] != tag) return false;
    val = megaSteCache.value[line];                      // hit : le mot caché
    if (size == 1)                                       // accès octet : moitié voulue
        val = (addr & 1) ? (val & 0xFF) : ((val >> 8) & 0xFF);
    return true;
}

bool Bus::megaSteCacheUpdate(uint32_t addr, int size, uint16_t val, bool write, bool super) {
    addr &= stmap::ADDR_MASK;
    if (!megaSteCacheable(addr, size, write, super)) return false;
    const uint16_t line = (addr >> 1) & 0x1FFF;
    const uint16_t tag  = (addr >> 14) & 0x3FF;
    if (size == 2) {                                     // accès mot : remplace la ligne
        megaSteCache.valid[line] = 1;
        megaSteCache.tag[line]   = tag;
        megaSteCache.value[line] = val;
        return true;
    }
    // Écriture octet : ne met à jour la ligne QUE si elle cache déjà ce mot (le
    // bus ne porte qu'un octet, pas de quoi remplir l'autre moitié de la ligne).
    if (megaSteCache.valid[line] && megaSteCache.tag[line] == tag) {
        val &= 0xFF;
        megaSteCache.value[line] = (addr & 1)
            ? uint16_t((megaSteCache.value[line] & 0xFF00) | val)
            : uint16_t((megaSteCache.value[line] & 0x00FF) | (val << 8));
        return true;
    }
    return false;
}

// -----------------------------------------------------------------------------
//  Accès DMA (FDC / ACSI) : cycles RAM du MCU (cf. Bus.hpp). Au-delà de l'espace
//  RAM de 4 Mo (compteur sur plus de 22 bits, configuration future à RAM étendue),
//  rien n'est câblé ici : lecture 0, écriture perdue — jamais de dispatch MMIO (un
//  registre whitelisté pourrait lever une bus error périphérique hors du try/catch
//  de Moira).
// -----------------------------------------------------------------------------
uint8_t Bus::dmaRead8(uint32_t addr) {
    addr &= stmap::ADDR_MASK;
    if (addr >= stRamWindowEnd()) return 0x00;
    // Carte de chaleur : Master/disque. Le flux arrive octet par octet : chaque
    // octet date sa cellule, celui qui l'ouvre la compte.
    if (heat_) heatNoteRamCycle(addr, 1, false, HeatMap::Source::Disk, !(addr & HeatMap::kCellMask));
    // Accès OCTET : une banque vide relit l'octet bas du bus ouvert (VoidMem_bget),
    // quelle que soit la largeur du dernier accès CPU.
    const uint8_t saved = ioAccessWidth_;
    ioAccessWidth_ = 1;
    const uint8_t v = ramCycleRead8(addr);
    ioAccessWidth_ = saved;
    return v;
}

void Bus::dmaWrite8(uint32_t addr, uint8_t v) {
    addr &= stmap::ADDR_MASK;
    if (addr >= stRamWindowEnd()) return;
    // Les vecteurs $0-$7 : la copie RAM EST écrite (cycle RAM). L'ancienne garde
    // « addr < 8 » protégeait l'idiome de reboot à chaud « move.l $4.w,a0 ; jmp (a0) »
    // d'un pointeur DMA dégénéré à 0 ; ce n'est plus nécessaire, toute lecture CPU de
    // $0-$7 rend la ROM (read8, rvec).
    if (watchHook && addr - watchBase_ < 0x300u) watchHook(addr, v);   // NEOST_WATCH (cf. write8)
    if (heat_) heatNoteRamCycle(addr, 1, true, HeatMap::Source::Disk, !(addr & HeatMap::kCellMask));   // cf. dmaRead8
    ramCycleWrite8(addr, v);
}

// Espace RAM ($0-$3FFFFF) décodé par le MMU — commun au CPU (hors $0-$7, servis
// par la ROM) et aux cycles RAM du MCU (vidéo, son DMA : ramCycleRead*).
uint8_t Bus::ramSpaceRead8(uint32_t addr) {
    const int64_t phys = mmuTranslate(addr);
    if (phys >= 0) return ram[static_cast<std::size_t>(phys)];
    // Banque vide / au-delà de la config MMU : rien ne pilote le bus de
    // données → on relit le dernier mot qui y a transité (cf. Hatari
    // VoidMem_bget/wget → regs.db). Pour un accès MOT (assemblé ici octet
    // par octet), l'adresse paire porte l'octet fort : le mot relu vaut
    // exactement cpuDb, comme VoidMem_wget.
    // [A] rapporté : Hatari cpu/memory.c:904-908 @ 36a8acf0, sur STF : « always return the last data word on
    // the bus read by the CPU ». [F] STE : le mot lu par le Shifter pourrait aussi compter ; cf. read8Slow.
    // Sensibilité mesurée le 2026-11-27 (tools/sensitivity_unknown.py, 57 runs de la collection
    // et du CD LGD) : $FF ou $00 à la place ne changent l'image que de The Union Demo (phase de
    // l'animation d'intro, avec $FF seulement) et d'E605 sur ST (114 pixels).
    NEOST_F("bus.open_bus_void_ram");
    if (ioAccessWidth_ >= 2) return uint8_t((addr & 1) ? cpuDb : cpuDb >> 8);
    return uint8_t(cpuDb);                       // accès octet : VoidMem_bget
}

// DMA vidéo : les banques présentes conservent leur chemin MMU ; une banque
// absente relit le mot du bus à la date de LOAD, pas à la fin de la ligne.
uint16_t Bus::videoRead16At(uint32_t addr, int64_t clock) {
    addr &= 0x3FFFFFu;
    if (addr + 1 < mmuFastLimit() || mmuTranslate(addr) >= 0) return ramCycleRead16(addr);
    NEOST_F("bus.video_void_bus_masters");
    if (!videoBusCount) return cpuDb;
    const uint32_t first = (videoBusNext + kVideoBusHistory - videoBusCount) % kVideoBusHistory;
    const auto at = [&](int64_t c) {
        uint32_t lo = 0, hi = videoBusCount;
        while (lo < hi) {
            const uint32_t mid = lo + (hi - lo) / 2;
            if (videoBusClock[(first + mid) % kVideoBusHistory] <= c) lo = mid + 1;
            else hi = mid;
        }
        return lo ? videoBusWord[(first + lo - 1) % kVideoBusHistory] : uint16_t(0);
    };
    const uint16_t w = at(clock);
    // [F] Phase du LOAD sur silicium ST (VideoCounter.cpp, commitScanline) : elle ne compte que si
    // une période LOAD plus tôt ou plus tard (±4 cycles) le bus portait un autre mot.
    if (!machineIsSte(machine) && (at(clock - 4) != w || at(clock + 4) != w)) NEOST_F("vc.load_phase_st");
    return w;
}

uint16_t Bus::ramCycleRead16Slow(uint32_t addr) {
    const uint8_t saved = ioAccessWidth_;
    ioAccessWidth_ = 2;
    const uint16_t hi = ramSpaceRead8(addr);
    const uint16_t v  = uint16_t((hi << 8) | ramSpaceRead8((addr + 1) & ramCycleMask()));
    ioAccessWidth_ = saved;
    return v;
}

// Lecture débogueur : même plan mémoire que read8 mais SANS effet de bord (pas
// de dispatch MMIO, pas de wait state, pas de bus error). Cf. Bus.hpp.
uint8_t Bus::peek8(uint32_t addr) const {
    addr = normalizeAddress(addr);
    if (novaMemorySelect(addr)) return nova_.peekMemory(addr - novaMemoryBase());
    if (dfbRegister(addr)) return dfbReadRegister(addr);
    if (wide32() && addr >= kTtRamBase) {
        const uint32_t off = addr - kTtRamBase;
        return off < ttRam.size() ? ttRam[off] : 0xFF;
    }
    if (addr < 8 && addr < rom.size()) return rom[addr];   // vecteurs reset : ROM (cf. read8Slow)
    if (addr < stRamWindowEnd()) {
        const int64_t phys = mmuTranslate(addr);
        return phys >= 0 ? ram[static_cast<std::size_t>(phys)] : 0xFF;
    }
    if (addr >= romBase && addr < romBase + romWindowSize())
        return addr < romBase + rom.size() ? rom[addr - romBase] : 0x00;
    uint32_t port;                           // même décodage que read8Slow (gamecart)
    if (cartPortSelect(addr, port))          // périphériques du port non consultés
        return port - stmap::CART_BASE < cart.size() ? cart[port - stmap::CART_BASE] : 0xFF;
    return 0xFF;                             // MMIO / trous : neutre, sans dispatch
}

bool Bus::peekMapped8(uint32_t addr, uint8_t& v) const {
    addr = normalizeAddress(addr);
    if (novaMemorySelect(addr)) { v = nova_.peekMemory(addr - novaMemoryBase()); return true; }
    if (dfbRegister(addr)) { v = dfbReadRegister(addr); return true; }
    if (wide32() && addr >= kTtRamBase) {
        const uint32_t off = addr - kTtRamBase;
        if (off >= ttRam.size()) return false;
        v = ttRam[off];
        return true;
    }
    if (addr < stRamWindowEnd()) {
        const int64_t phys = mmuTranslate(addr);
        if (phys < 0) return false;
        v = ram[static_cast<std::size_t>(phys)];
        return true;
    }
    if (addr >= romBase && addr < romBase + rom.size()) { v = rom[addr - romBase]; return true; }
    uint32_t port;
    if (cartPortSelect(addr, port) && port - stmap::CART_BASE < cart.size()) {
        v = cart[port - stmap::CART_BASE];
        return true;
    }
    return false;
}

bool Bus::pokeRam8(uint32_t addr, uint8_t v) {
    addr = normalizeAddress(addr);
    if (novaMemorySelect(addr) || dfbRegister(addr)) return false;
    if (wide32() && addr >= kTtRamBase) {
        const uint32_t off = addr - kTtRamBase;
        if (off >= ttRam.size()) return false;
        ttRam[off] = v;
        return true;
    }
    if (addr >= stRamWindowEnd()) return false;
    const int64_t phys = mmuTranslate(addr);
    if (phys < 0) return false;
    ram[static_cast<std::size_t>(phys)] = v;
    return true;
}

bool Bus::ramAt(uint32_t addr) const {
    addr = normalizeAddress(addr);
    if (novaMemorySelect(addr) || dfbRegister(addr)) return false;
    if (wide32() && addr >= kTtRamBase) return addr - kTtRamBase < ttRam.size();
    return addr < stRamWindowEnd() && mmuTranslate(addr) >= 0;
}

// Vecteurs reset $0-$7 : recopie ROM → RAM (STMemory_SetDefaultConfig). Écrit la
// RAM physique directement — l'écriture CPU y fauterait (miroir ROM, cf. busFaultN).
// Le CPU ne lit plus cette copie (read8Slow sert la ROM) ; la vidéo et les DMA,
// qui font des cycles RAM, la voient.
void Bus::seedResetVectors() {
    const std::size_t n = std::min<std::size_t>(8, std::min(rom.size(), ram.size()));
    for (std::size_t i = 0; i < n; ++i) ram[i] = rom[i];
}

// --- Accès 16/32 bits : le 68000 est big-endian, on assemble octet par octet --
// Largeur de l'accès en cours, rendue à la sortie MÊME par exception : une bus error levée
// par un périphérique au milieu d'un mot ($FF9200.w en écriture sur STE) laissait la
// largeur à 2 pour toujours — ombre impaire du PSG muette, octet $FF8604 sans faute.
namespace {
struct AccessWidth {
    uint8_t& width;
    const uint8_t saved;
    explicit AccessWidth(uint8_t& w) : width(w), saved(w) {}
    ~AccessWidth() { width = saved; }
};
}
uint16_t Bus::read16Slow(uint32_t addr) {
    AccessWidth width(ioAccessWidth_);
    if (heat_ && width.saved < 2) heatFirst_ = normalizeAddress(addr);   // cf. heatCounts
    ioAccessWidth_ = 2;
    // [C, contrat du pilote] EmuTOS bios/nova.c, VGAREG_W : ordre ISA sur
    // les ports VGA, indépendamment de l'ordre des octets de la mémoire vidéo.
    if (!(addr & 1) && nova_.wideIo() && novaIoSelect(normalizeAddress(addr))) {
        const uint16_t lo = read8(addr);
        return uint16_t(lo | (uint16_t(read8(addr + 1)) << 8));
    }
    // Séquencement EXPLICITE octet fort puis octet faible : les opérandes de « | »
    // ne sont pas ordonnés en C++, or la MMIO a des effets de bord — l'ordre des
    // dispatchs doit être reproductible quel que soit le compilateur (déterminisme
    // du headless clang/gcc).
    const uint16_t hi = read8(addr);
    const uint16_t v  = static_cast<uint16_t>((hi << 8) | read8(addr + 1));
    return v;
}
uint32_t Bus::read32(uint32_t addr) {
    if (fastRamSpan(addr, 4)) {                // RAM rapide : cf. Bus::fastRamSpan
        const uint8_t* p = &ttRam[addr - kTtRamBase];
        return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
    }
    AccessWidth width(ioAccessWidth_);
    if (heat_ && width.saved < 2) heatFirst_ = normalizeAddress(addr);   // cf. heatCounts
    ioAccessWidth_ = 4;
    const uint32_t hi = read16(addr);          // séquencé : mot fort d'abord (cf. read16)
    const uint32_t v  = (hi << 16) | read16(addr + 2);
    return v;
}
void Bus::write16(uint32_t addr, uint16_t v) {
    // Le décodage 24 bits précède aussi le raccourci atomique du blitter.
    if (!wide32()) addr &= stmap::ADDR_MASK;
    else if (!watchHook && fastRamSpanWide(addr, 2)) {   // RAM rapide : cf. Bus::fastRamSpan
        uint8_t* p = &ttRam[addr - kTtRamBase];
        p[0] = uint8_t(v >> 8); p[1] = uint8_t(v);
        return;
    }
    AccessWidth width(ioAccessWidth_);
    if (heat_ && width.saved < 2) heatFirst_ = normalizeAddress(addr);   // cf. heatCounts
    ioAccessWidth_ = 2;
    if (!(addr & 1) && nova_.wideIo() && novaIoSelect(normalizeAddress(addr))) {
        write8(addr, static_cast<uint8_t>(v));
        write8(addr + 1, static_cast<uint8_t>(v >> 8));
        return;
    }
    // Blitter ($FF8A00-$FF8A3F) : écriture MOT atomique — le registre contrôle
    // (BUSY, $FF8A3C) et le skew ($FF8A3D) tiennent dans un même mot ; il faut poser
    // les DEUX octets avant que BUSY ne démarre run() (sinon skew périmé → plans
    // d'icône désalignés). Cf. Blitter::write16.
    if (addr >= 0xFF8A00 && addr + 1 <= 0xFF8A3F && blitter && machineHasBlitter(machine)) {
        // Carte de chaleur : ce raccourci évite write8Slow, la note se fait ici.
        if (heat_) heatNoteAccess(addr, 2, true, true);
        blitter->write16(addr, v);
        return;
    }
    write8(addr,     static_cast<uint8_t>(v >> 8));
    write8(addr + 1, static_cast<uint8_t>(v));
}
void Bus::write32(uint32_t addr, uint32_t v) {
    if (!wide32()) addr &= stmap::ADDR_MASK;
    else if (!watchHook && fastRamSpanWide(addr, 4)) {   // RAM rapide : cf. Bus::fastRamSpan
        uint8_t* p = &ttRam[addr - kTtRamBase];
        p[0] = uint8_t(v >> 24); p[1] = uint8_t(v >> 16); p[2] = uint8_t(v >> 8); p[3] = uint8_t(v);
        return;
    }
    AccessWidth width(ioAccessWidth_);
    if (heat_ && width.saved < 2) heatFirst_ = normalizeAddress(addr);   // cf. heatCounts
    ioAccessWidth_ = 4;
    if (addr >= 0xFF8A00 && addr + 3 <= 0xFF8A3F && blitter && machineHasBlitter(machine)) {
        if (heat_) heatNoteAccess(addr, 4, true, true);   // cf. write16
        blitter->write32(addr, v);    // écriture LONG atomique (idem write16)
        return;
    }
    write16(addr,     static_cast<uint16_t>(v >> 16));
    write16(addr + 2, static_cast<uint16_t>(v));
}

// -----------------------------------------------------------------------------
//  Dispatch MMIO ($FF8000-$FFFFFF). Chaque puce expose read8/write8 ; le bus
//  ne fait QUE router, il ne connaît pas les détails internes des composants.
// -----------------------------------------------------------------------------
// =============================================================================
//  A31 — dispatch MMIO par TABLE (cf. Bus.hpp § TABLE DE PLAGES MMIO).
//
//  Les corps ci-dessous sont les anciennes branches des deux chaînes de `if`,
//  déplacées TELLES QUELLES : mêmes wait states, mêmes updateIpl(), mêmes octets
//  « void », même ordre d'effets. Le seul changement est QUI les appelle.
// =============================================================================
uint8_t Bus::rdShifter(uint32_t a) { return shifter->read8(a); }
void Bus::wrShifter(uint32_t a, uint8_t v) {
    if (machine == MachineType::Tt && a >= 0xFF8240u && a < 0xFF8260u) {
        // [B] Atari TT030 Hardware Reference Manual, §V : format ST Rrrr,
        // format TT rrrR et sélection de banque ST sur $FF8263.
        // [C] EmuTOS bios/screen.c @ 05285e51, setcolor : les écritures ST
        // mettent à jour les couleurs TT correspondantes.
        // [D] Hatari video.c @ 36a8acf0, Video_TTColorRegs_STRegWrite :
        // seules les écritures mot/long commandent la palette ST sur TT.
        if (ioAccessWidth_ < 2) return;
        shifter->beforeTtPaletteChange();
        const unsigned index = (a - 0xFF8240u) / 2;
        const unsigned bank = ttVideoMode() & 15;
        const unsigned off = (bank * 16 + index) * 2;
        const uint16_t previous = shifter->palette[index];
        const uint16_t st = ((a & 1) ? (previous & 0xFF00) | v
                                     : (previous & 0x00FF) | (uint16_t(v) << 8)) & 0x0FFF;
        shifter->palette[index] = st;
        const uint16_t tt = uint16_t(((st & 0x777) << 1) | ((st & 0x888) >> 3));
        ttPalette_[off] = uint8_t(tt >> 8);
        ttPalette_[off + 1] = uint8_t(tt);
        return;
    }
    // [B] Manuel TT §III.8.1 : les deux registres sélectionnent la résolution.
    if (machine == MachineType::Tt && a == 0xFF8260u)
        ttVideoMode_[0] = uint8_t((ttVideoMode_[0] & 0x90) | (v & 3));
    shifter->write8(a, v);
}

uint16_t Bus::stPaletteWord(unsigned index) const {
    index &= 15;
    if (machine == MachineType::Tt) {
        // TT rrrR → ST Rrrr : réciproque de la conversion de wrShifter.
        const uint16_t tt = ttVideoPalette(uint8_t((ttVideoMode() & 15) * 16 + index));
        return uint16_t(((tt >> 1) & 0x777) | ((tt & 0x111) << 3));
    }
    if (machine == MachineType::Falcon) return uint16_t(videl_.reg16(0x40 + 2 * index) & 0x0FFF);
    return uint16_t(shifter->palette[index] & 0x0FFF);
}

void Bus::setStPaletteWord(unsigned index, uint16_t st) {
    index &= 15;
    st &= 0x0FFF;
    if (machine == MachineType::Tt) {
        // Comme une écriture mot du CPU (wrShifter) : registre ST et entrée de la banque TT.
        shifter->beforeTtPaletteChange();
        shifter->palette[index] = st;
        const unsigned off = ((ttVideoMode() & 15) * 16 + index) * 2;
        const uint16_t tt = uint16_t(((st & 0x777) << 1) | ((st & 0x888) >> 3));
        ttPalette_[off] = uint8_t(tt >> 8);
        ttPalette_[off + 1] = uint8_t(tt);
        return;
    }
    if (machine == MachineType::Falcon) {
        // Écriture mot : Videl::write8 avec la largeur 2, octet haut puis octet bas.
        const uint32_t a = 0xFF8240u + 2 * index;
        videl_.write8(a, uint8_t(st >> 8), 2);
        videl_.write8(a + 1, uint8_t(st), 2);
        return;
    }
    shifter->palette[index] = st;
}

// Le YM2149 (2 registres : sélecteur $FF8800, donnée $FF8802) est MIROIRÉ sur tout
// $FF8800-$FF88FF (le matériel ne décode que A1, cf. Hatari IoMem_Init shadow PSG) :
// psg->read8 décode par (addr & 3), donc le miroir est géré tel quel.
uint8_t Bus::rdPsg(uint32_t a) {
    if (cpu) cpu->addPsgWaitCycles(a);     // attente du YM2149, cf. Cpu68k
    return psg->read8(a);
}
void Bus::wrPsg(uint32_t a, uint8_t v) {
    if (cpu) cpu->addPsgWaitCycles(a);
    // Écriture OCTET (ou movep) sur adresse IMPAIRE : ombre du registre pair — le YM
    // ne décode pas A0, $FF8801 agit comme $FF8800 (sélecteur) et $FF8803 comme
    // $FF8802 (donnée). Port de PSG_ff8801/ff8803_WriteByte (le fix « X-Out musique
    // muette » d'Hatari). L'octet impair d'un accès MOT reste ignoré (il est porté
    // par l'octet pair du même accès, comme chez Hatari).
    if (a & 1) {
        if (ioAccessWidth() == 1) psg->write8(a & ~1u, v);
        return;
    }
    psg->write8(a, v);
}

uint8_t Bus::rdFdc(uint32_t a) {
    // Le registre de densité est câblé seulement sur Mega STE (ioMem.c).
    // Ailleurs, les octets autorisés par la carte des bus errors sont void.
    if (a >= 0xFF860E && machine != MachineType::MegaSte && !machineHas68030(machine)) return 0xFF;
    return fdc->read8(a);
}
void    Bus::wrFdc(uint32_t a, uint8_t v) {
    if (a >= 0xFF860E && machine != MachineType::MegaSte && !machineHas68030(machine)) return;
    fdc->write8(a, v);
    if (cpu) cpu->updateIpl();            // l'INTRQ FDC (GPIP5) a pu changer
}

// Les relectures tirées de la netlist du GST MCU ne valent que pour le STE.
uint8_t Bus::rdDmaSnd(uint32_t a) { dmasnd->steNetlist = machine == MachineType::Ste; return dmasnd->read8(a); }
void    Bus::wrDmaSnd(uint32_t a, uint8_t v) { dmasnd->steNetlist = machine == MachineType::Ste; dmasnd->write8(a, v); }

uint8_t Bus::rdBlitter(uint32_t a) { return blitter->read8(a); }        // Mega ST/STE
void    Bus::wrBlitter(uint32_t a, uint8_t v) { blitter->write8(a, v); }

uint8_t Bus::rdMfp(uint32_t a) {
    // $FFFA31-$FFFA3F (impairs) : VOID chez Hatari ([D] ioMemTabST.c:143-150 @ f0736b24,
    // IoMem_VoidRead) — lecture 0xFF, AUCUN wait-state (pas de handler). Le dernier
    // registre câblé est l'UDR USART à $FFFA2F.
    // Octets PAIRS : non décodés par le 68901 (registres sur adresses impaires).
    // Atteignables seulement par un accès MOT (la whitelist faute l'accès octet) :
    // chez Hatari l'octet pair passe alors par IoMem_BusErrorEvenReadAccess → 0xFF,
    // jamais par la puce. Sans ce filtre, les default du MFP en faisaient des
    // cellules RAM fantômes.
    if (!(a & 1)) NEOST_F("bus.open_bus_mfp_even_c");
    if (!(a & 1) || (a & 0x3F) >= 0x31) return 0xFF;
    // Attente du MFP (cf. Cpu68k::addMfpWaitCycles) facturée UNE fois par accès : seul
    // l'octet IMPAIR porte un registre câblé, l'octet pair d'un accès mot n'ajoute rien.
    // Accès du blitter (maître de bus, Blitter::readWord) : rien n'est facturé au
    // CPU, le blitter compte ses propres 4 cycles par accès.
    // [D-RTL] L'attente du 68901 allonge pourtant son cycle : stBlitter.sv:332-349 (J. Cwik), MiSTery @ a00deb5, reste
    //     en S4 tant que ni /DTACK ni /BERR ne sont vus. Non porté : NeoST rend cet accès trop court.
    // [F] De combien : 3 ou 4 cycles si la phase est celle du 68000 (Cpu68k::addMfpWaitCycles). Tranché par : une
    //     mesure d'un blit vers $FFFA01 sur un vrai STE.
    if (blitterMasterAccess) NEOST_F("bus.blitter_mfp_dtack_a");
    if (cpu && !blitterMasterAccess) cpu->addMfpWaitCycles();
    Mfp* chip = a >= 0xFFFA80u ? mfpTt : mfp;
    const uint8_t v = chip->read8(a);
    if (cpu) cpu->updateIpl();            // l'état d'IRQ a pu changer
    return v;
}
void Bus::wrMfp(uint32_t a, uint8_t v) {
    // $FFFA31-$FFFA3F : void — écriture ABSORBÉE sans wait-state (cf. rdMfp) ;
    // l'ancien chemin en faisait 8 octets de RAM relisible cachés dans le MFP.
    // Octets PAIRS : non décodés, écriture jetée (IoMem_BusErrorEvenWriteAccess).
    if (!(a & 1) || (a & 0x3F) >= 0x31) return;
    if (blitterMasterAccess) NEOST_F("bus.blitter_mfp_dtack_b");
    if (cpu && !blitterMasterAccess) cpu->addMfpWaitCycles(true);   // cf. rdMfp
    Mfp* chip = a >= 0xFFFA80u ? mfpTt : mfp;
    chip->write8(a, v);
    if (chip == mfpTt && scc && (a == 0xFFFA9Du || a == 0xFFFAA3u))
        scc->updateTtClock();
    if (cpu) cpu->updateIpl();            // (dé)masquage, fin d'interruption...
}

// --- ACIA 6850 clavier ($FFFC00/02) et MIDI ($FFFC04/06) -----------------------
// Octets impairs $FFFC01/03/05/07 : la puce est câblée sur D8-D15 seulement.
// STE — [B] ST-4081 feuille 3 (ST4081S.PDF, sha256 935c4dd9), porte P3027 : N6850 = IDEV, IAS, IVMA et
//     A[15:3] = $FC0, SANS UDS/LDS ; P3025 et P3083 : /VPA couvre tout $FFFC00-$FFFDFF. [D] MiSTery atarist_sdram.sv:697-704,727-731 @ a00deb5b câble
//     cs = n6850 & ±A2, rs = A1, din = D15:8. Un accès octet impair est donc un vrai cycle
//     de la puce (cycle VPA, attente E-clock) :
//       · en ÉCRITURE, le 68000 recopie l'octet sur les deux moitiés du bus — [D] fx68k
//         fx68k.sv:1783-1786 @ 0602ee46 (dob[15:8] <= dobInput[7:0] en cycle octet) — et la
//         puce latche D8-D15 : `move.b #3,$FFFC01` est un master reset de l'ACIA clavier ;
//       · en LECTURE, la puce répond sur D8-D15 (une lecture de $FFFC03 consomme RDR comme
//         $FFFC02) mais le CPU prend D0-D7, que personne ne pilote : $FF, la convention du
//         bus ouvert de cette zone ([F], cf. read8Slow), comme MiSTery (cpu_din tiré à $FF).
//     Le schéma du Sparrow (Atari Israel, SPARROW MOTHERBOARD feuille 2/5, 12 mars 1991,
//     extern/datasheets/asic/Atari_ASICs/PCB/Atari_Sparrow.pdf p. 5) montre le même câblage
//     des deux MC6850 : D0-D7 de la puce sur D8-D15, RS sur A1, CS0 = N6850, CS1/CS2 sur A2.
// Mega STE — [B] schéma rév. 2 (25 avril 1990, sha256 db281030…) : f. 5, U501 est un GSTMCU, broche 48 = N6850 ;
//     f. 3, D0-D7 des deux MC6850 sur D8-D15, sélection sur N6850 et A2, RS sur A1. Même décodage que le STE.
// ST / Mega ST — [F] pas de netlist du GLUE : on garde les octets impairs « void » d'Hatari
//     ([D] ioMemTabST.c @ f0736b24, IoMem_VoidRead/Write, sans attente). Tranché par : la netlist du GLUE.
// Un accès MOT n'est qu'UN cycle bus : son octet impair n'ajoute ni effet ni attente.
bool Bus::aciaOddByteIsChipCycle(uint32_t a) const {
    return (a & 1) && (machine == MachineType::Ste || machine == MachineType::MegaSte) && ioAccessWidth() == 1;
}
uint8_t Bus::rdIkbd(uint32_t a) {
    if (a & 1) {
        if (!aciaOddByteIsChipCycle(a)) { NEOST_F("bus.st_acia_odd_a"); return 0xFF; }   // void (ST, Mega ST, octet bas d'un mot)
        NEOST_F("bus.ste_acia_odd_a");
        if (cpu) cpu->addAciaWaitCycles();
        (void)ikbd->read8(a & ~1u);                     // la puce répond sur D8-D15
        if (cpu) cpu->updateIpl();
        return 0xFF;                                    // D0-D7 non pilotés
    }
    if (cpu) cpu->addAciaWaitCycles();    // wait state ACIA (6 cyc + E-Clock)
    const uint8_t v = ikbd->read8(a);     // ACIA clavier $FFFC00/$FFFC02
    if (cpu) cpu->updateIpl();
    return v;
}
void Bus::wrIkbd(uint32_t a, uint8_t v) {
    if ((a & 1) && !aciaOddByteIsChipCycle(a)) { NEOST_F("bus.st_acia_odd_b"); return; }   // void — écriture absorbée
    if (cpu) cpu->addAciaWaitCycles();
    ikbd->write8(a & ~1u, v);             // octet recopié sur D8-D15 (cf. en-tête)
    if (cpu) cpu->updateIpl();
}

uint8_t Bus::rdMidi(uint32_t a) {
    if (a & 1) {                          // cf. rdIkbd
        if (!aciaOddByteIsChipCycle(a)) { NEOST_F("bus.st_acia_odd_c"); return 0xFF; }
        NEOST_F("bus.ste_acia_odd_b");
        if (cpu) cpu->addAciaWaitCycles();
        (void)midi->read8(a & ~1u);
        if (cpu) cpu->updateIpl();
        return 0xFF;
    }
    if (cpu) cpu->addAciaWaitCycles();    // ACIA MIDI : même timing que l'ACIA clavier
    const uint8_t v = midi->read8(a);     // ACIA MIDI ($FFFC04/06) — bouclage OUT→IN
    if (cpu) cpu->updateIpl();            // une lecture peut effacer l'IRQ ACIA
    return v;
}
void Bus::wrMidi(uint32_t a, uint8_t v) {
    if ((a & 1) && !aciaOddByteIsChipCycle(a)) { NEOST_F("bus.st_acia_odd_d"); return; }   // void — écriture absorbée
    if (cpu) cpu->addAciaWaitCycles();
    midi->write8(a & ~1u, v);
    if (cpu) cpu->updateIpl();            // un octet bouclé peut lever l'IRQ ACIA
}

// Mega ST / Mega STE : cycle /VPA (cf. vpaCycleWait).
uint8_t Bus::rdRtc(uint32_t a) { vpaCycleWait(a); return rtc->read8(a); }
void    Bus::wrRtc(uint32_t a, uint8_t v) { vpaCycleWait(a); rtc->write8(a, v); }

// STE / Mega STE : joypads / paddles / lightpen + DIP switches Mega STE
// ($FF9200-$FF9223). Port fidèle de Hatari joy.c via StePads (multiplexage par le
// masque écrit en $FF9202, mapping directions/feu des pads A/B, valeurs au repos).
// L'octet HAUT de $FF9200 = DIP Mega STE (0xBF par défaut ; logique inversée, cf.
// StePads / IoMemTabMegaSTE_DIPSwitches_Read). Les registres mots ($FF9200/02/20/22)
// renvoient l'octet voulu en big-endian (haut = adresse paire).
uint8_t Bus::rdStePads(uint32_t a) {
    // [D] Hatari src/ioMemTabFalcon.c:171-174 @ 36a8acf0, DIP par défaut. Lu avant la
    // garde d'accès octet des pads STE : le Falcon ne l'applique pas à ce registre.
    // [B] SG C303062-001 schéma rév. L (8/06/93, SHA-256 05c2d222…) f. 6 (p. PDF 160, relu à
    //     600 ppp) : ponts U47 « HALF MOONS » vers la masse, rappels P10 10 k (pont fermé = 0),
    //     lus par U43 sous XBUTTON ; le pont k (broches k et 17−k) attaque, dans l'ordre,
    //     1A1-1A4 puis 2A1-2A4, donc DATA(7+k) : pont k = bit k−1 de l'octet haut. Les mentions
    //     « QUAD DENS. FLOP. », « HIGH SPEED FLOP. », « SOUND DMA » sont à la hauteur des
    //     ponts 6, 7 et 8 (bits 5-7). [B] SG § 2.1.9 (p. PDF 33) les numérote 5, 6, 7 sur un
    //     DIP « U57 » : 5 « Off = Quad Density Floppy / On = Don't Care », 6 « Off = AJAX
    //     Installed (1.44MB) / On = 1772 Installed (720K) », 7 « Off = No DMA Sound Hardware /
    //     On = DMA Sound Hardware Installed ». [D] Hatari ioMemTabFalcon.c:158-170 @ 36a8acf0
    //     suit le schéma : ponts 6-8, « connected » = 0 = l'état « Off » du texte.
    // [A] Position des ponts d'une carte de série : photo d'exxos (« The LaST upgrade, part 28, Falcon ROM
    //     Wait States », 2018, exxosforum.co.uk/atari/last/FALCWS, FALCWS.JPG) : sur U47, seul le pont 7 est
    //     soudé. [B] La même soudure, « U57 pin 7 to pin 10 », est la seule de U57 dans « Falcon 030 Production
    //     Procedure » rév. 1 (techpubs, MFG_PROC/SP_MFG_4.DOC, juillet 1992). Pont fermé = 0, donc bit 6 seul à 0 :
    //     $BF, déduit de ces deux relevés, le registre lui-même n'ayant pas été lu.
    // [B] Sens des bits, source du diagnostic d'Atari (techpubs, DIAGS/SWITCHES.S, 1992) : bit 7 son DMA,
    //     bit 6 disquette lente, bit 5 quad.
    if (machine == MachineType::Falcon && a == 0xFF9200) return 0xBF;
    // Accès OCTET interdits (port joy.c) : $FF9200 « n'aime pas être lu en octet »
    // à l'adresse PAIRE ($FF9201 reste lisible en octet), et les mots lightpen
    // $FF9220/22 ne se lisent qu'en mot → bus error déclenchée par le périphérique
    // (comme le FDC $FF8604 en mode octet).
    // Pas sur Falcon : [A] tests/buserror/results/fal_n_b.txt et fal_c_b.txt (archive
    // Hatari @ 36a8acf0, relevés sur un vrai Falcon, la carte Magnum de fal_n ne touchant
    // que $FF8060-$FF8063, commit Hatari 95ba6079) : les octets $FF9200-$FF9203 et
    // $FF9220-$FF9223 s'y lisent sans faute, dans les deux modes de bus. Rejoué de bout en
    // bout par tools/run_hatari_suite.py (buserror-falcon-b).
    if (ioAccessWidth_ == 1 && cpu && machine != MachineType::Falcon
        && (a == 0xFF9200 || (a >= 0xFF9220 && a <= 0xFF9223))) {
        cpu->triggerBusError(a, false);   // longjmp/throw, sauf double faute
        return 0xFF;                      // double faute → CPU halté
    }
    switch (a) {
        // $FF9200.w : boutons feu (octet bas) + DIP Mega STE (octet haut).
        case 0xFF9200: return uint8_t(stePads.readButtonsDip(stePadButtons_[0], stePadButtons_[1]) >> 8);   // DIP
        case 0xFF9201: return uint8_t(stePads.readButtonsDip(stePadButtons_[0], stePadButtons_[1]) & 0xFF); // boutons
        // $FF9202.w : directions + boutons (info utile dans l'octet HAUT $FF9202).
        case 0xFF9202: return uint8_t(stePads.readDirections(stePadButtons_[0], stePadButtons_[1]) >> 8);
        case 0xFF9203: {                     // lire l'octet bas invalide la sélection (JOYWE)
            const uint8_t v = uint8_t(stePads.readDirections(stePadButtons_[0], stePadButtons_[1]) & 0xFF);
            if (machineIsSte(machine)) stePads.noteLowByteRead();   // même puce sur les deux
            return v;
        }
        // Paddle/analogique X/Y ($FF9211/13/15/17) : axes hôte ou repli numérique,
        // plage $04-$43 (cf. StePads::readAnalog).
        case 0xFF9211: case 0xFF9213:
        case 0xFF9215: case 0xFF9217: return stePads.readAnalog(a);
        // Lightpen X/Y ($FF9220-$FF9223) : non supporté → 0 (mots à $FF9220/22).
        case 0xFF9220: case 0xFF9221:
        case 0xFF9222: case 0xFF9223: return uint8_t(stePads.readLightpen() >> (a & 1 ? 0 : 8));
        // Octets non décodés de la plage ($FF9204-$FF9210, etc.) : au repos.
        default: return 0xFF;
    }
}
void Bus::wrStePads(uint32_t a, uint8_t v) {
    // $FF9202 = latch de sélection des lignes des joypads (cf.
    // Joy_StePadMulti_WriteWord). Les autres registres $FF92xx sont en lecture
    // seule / sans effet (joy.c : Joy_StePadButtons_DIPSwitches_WriteWord ne fait rien).
    // On latche les deux octets du mot $FF9202/$FF9203.
    if (a == 0xFF9202 || a == 0xFF9203) { stePads.writeSelectByte(a, v); return; }
    // STE, Mega STE : le GST MCU n'acquitte $FF9200-01, $FF9210-17 et $FF9220-23 qu'en
    // LECTURE ([B] netlist 4081 : BUTR/PADR/PENR contiennent IRWZ) → toute écriture
    // fait bus error. [B] Vecteurs de test d'Atari (COMB.PRN, sha256 0b673f09…) : écrire $FF9200, $FF9210
    // ou $FF9220 laisse /DTACK à 1. [B] Mega STE : même puce (U501, schéma rév. 2 f. 5).
    // … sauf quand le maître du bus est le BLITTER : la faute est celle du 68000, et la
    // lever d'ici faisait traverser une moira::BusError à un blit en cours
    // (blitterMasterAccess resté vrai, faute sur une adresse que le CPU n'a pas touchée).
    // L'écriture du blitter est simplement perdue.
    if (machineIsSte(machine) && cpu) {
        if (!blitterMasterAccess) cpu->triggerBusError(a, true);
        return;
    }
    // [D] Falcon : écriture ignorée sans faute, octet compris. La netlist du COMBEL (docs/COMBEL_NETLIST.md @ v0.1) décode
    // l'écriture comme la lecture. ≠ [D] Hatari joy.c:574 @ 36a8acf0 : faute sur l'octet $FF9200.
}

// Registre Cache/CPU MegaSTE $FF8E21, relisible (latch écrit par TOS 2.x). cf.
// Bus.hpp megaSteCacheCtrl. [B] La PAL U11 ne pilote que D0 et D1 en lecture ; [F] bits 7-2 relus tels qu'écrits. $FF8E20/22/23 restent « void » (→ glue → 0xFF).
uint8_t Bus::rdMsteCtl(uint32_t) { return megaSteCacheCtrl; }
void Bus::wrMsteCtl(uint32_t, uint8_t v) {
    // Contrainte matérielle « le cache ne peut être actif qu'à 16 MHz » — si bit0
    // (cache) est demandé alors que bit1 (vitesse) = 0 (8 MHz), le matériel force
    // bit0 à 0 ([B] PAL U11, SYSCTL.DOC, sha256 ccf64bcf… : CE n'est tenu que sous C8S, 16 MHz ; Hatari de même,
    // IoMemTabMegaSTE_CacheCpuCtrl_WriteByte). EFFET réel (port
    // MegaSTE_CPU_Cache_Update) : cache désactivé → invalidation complète ; bit1 →
    // bascule du débit cycles 8/16 MHz du cœur CPU.
    if ((v & 0x02) == 0 && (v & 0x01)) v &= 0xFE;   // cache impossible à 8 MHz
    // L'ACSI compte son délai en cycles CPU, le Scheduler en cycles bus 8 MHz.
    // Conserver le nombre de cycles CPU restants lors d'une bascule 8/16 MHz.
    if (fdc) fdc->onCpuSpeedChange((megaSteCacheCtrl & 2) != 0, (v & 2) != 0);
    megaSteCacheCtrl = v;
    if ((v & 0x01) == 0) megaSteCacheFlush();
    if (cpu) cpu->setMegaSteSpeed((v & 0x02) != 0);
}

// Coprocesseur MC68881 optionnel ($FFFA40-$FFFA5F) — cf. Fpu.hpp. Quand il est
// absent (défaut), la zone n'est pas whitelistée → bus error avant d'arriver ici.
uint8_t Bus::rdFpu(uint32_t a) { return fpu.read8(a); }
void    Bus::wrFpu(uint32_t a, uint8_t v) { fpu.write8(a, v); }

// SCU MegaSTE : registres d'interruption ($FF8E01-$FF8E0F). cf. Scu.hpp.
uint8_t Bus::rdScu(uint32_t a) { return scu.read8(a); }
void    Bus::wrScu(uint32_t a, uint8_t v) {
    // Écrire un masque (dé)masque des IRQ → on recalcule l'IPL CPU (gating conditionnel).
    if (scu.write8(a, v) && cpu) cpu->updateIpl();
}

// SCC Z85C30 ($FF8C80-$FF8C87) — Mega STE. Lecture comme écriture peuvent (dé)masquer
// l'IRQ niveau 5.
uint8_t Bus::rdScc(uint32_t a) {
    if (cpu) cpu->addSccWaitCycles(a);
    const uint8_t v = scc->read8(a);
    if (machine == MachineType::Tt) runTtSccDma();
    if (cpu) cpu->updateIpl();
    return v;
}
void Bus::wrScc(uint32_t a, uint8_t v) {
    if (cpu) cpu->addSccWaitCycles(a);
    scc->write8(a, v);
    if (machine == MachineType::Tt) runTtSccDma();
    if (cpu) cpu->updateIpl();
}

// --- Falcon030 : COMBEL, VIDEL, Crossbar (GPIO), NVRAM, DSP ----------------------
// Corps des anciennes branches `if (machine == Falcon)` de mmioRead8/mmioWrite8,
// déplacés tels quels dans la table (lot 0 du socle Falcon).
Bus::FalconMonitor Bus::falconMonitorType() const {
    // --mono et l'interface posent le moniteur mono par Mfp::colorMonitor ; le type
    // couleur (RGB, VGA, TV) vient de falconMonitor.
    if (mfp && !mfp->colorMonitor()) return FalconMonitor::Mono;
    return falconMonitor == FalconMonitor::Mono ? FalconMonitor::Vga : falconMonitor;
}

// $FF8006 en lecture : straps du moniteur, de la mémoire et ponts de configuration.
// [B] Atari Falcon030 Service Guide C303062-001 (1ᵉʳ oct. 1992), SHA-256 05c2d222…,
//     schéma C303007-001 rév. L du 8/06/93, f. 6 (p. PDF 160) : le 74LS244 U42, validé par
//     R8006 (COMBEL br. 43, f. 4), lit sur DATA8-15 : 1A1-1A4 = ponts 1-4 de U46 « HALF
//     MOONS » (mentions « RAM WAIT STATE », « 16/32 VIDEO BUS », « ROM WAIT STATE » ×2) →
//     bits 0-3 ; 2A1-2A2 = DRAM0/DRAM1 (mentions « DRAM TYPE ») → bits 4-5 ; 2A3-2A4 = V0/V1
//     « MONITOR TYPE » → bits 6-7. Chaque pont relie sa ligne à la masse, rappel 10 k (P9) :
//     pont fermé = 0. Le § 2.1.9 (p. 27 imprimée, p. PDF 33) appelle « U56 » ces ponts
//     (U56 est le COMBEL sur le schéma rév. L) : segment 1 « On = 1 Wait State DRAMs »,
//     2 « On = 32-bit Video Bus / Off = 16-bit », 3-4 « Off Off = 0, Off On = 1, On Off = 2
//     Wait State ROMs ». Ici texte et schéma s'accordent sur les numéros (ponts 1-4 = bits
//     0-3) ; polarité : cf. les bits 3-0 plus bas.
//  · bits 7-6 = M1:M0 (cf. FalconMonitor, [B] Toolkit Hardware.14-15 ; V1:V0 du schéma).
//  · bits 5-4 = DRAM1:DRAM0, taille de la ST-RAM. [B] SG § 2.1.5.1 : deux broches de
//    configuration de la carte mémoire. [D] Codage : Hatari stMemory.c:421-445 @ 36a8acf0
//    (« After some tests », relevé empirique) : TOS y lit aussi le bit 1 — 1 Mio $06, 4 Mio
//    $16, 14 Mio $26 —, alors que le schéma met sur ce bit le pont « 16/32 VIDEO BUS ».
//  · bits 3-0 = ponts U46 1-4, $6. [A] Falcon de série d'exxos (« Falcon ROM Wait States », 2018, cf.
//    rdStePads), ROM chronométrée à GEMBench 5 : 165 % ponts 1 et 4 soudés (réglage d'origine, déduit de la
//    capture « avant »), 142 % avec 1 et 3, 196 % avec 1, 3 et 4 ou 1 seul. Pont fermé = 0 ([B] schéma), donc
//    0110. « On » du § 2.1.9 est donc un pont soudé pour les segments 3 et 4 : 1 attente ROM d'origine, et non
//    les 2 de l'en-tête de Hatari ([D] stMemory.c:397-445 @ 36a8acf0, même valeur). Le segment 2 est ouvert,
//    alors que le bus vidéo du Falcon livré fait 32 bits : le guide s'y lit à l'inverse.
//    [D] La liaison que le schéma ne montre pas : le COMBEL copie DATA8-13 au passage de chaque lecture de
//    $FF8006 (netlist, docs/COMBEL_NETLIST.md @ v0.1). Avec $x6, il rend ensuite 4 horloges en RAM et 5 en ROM ;
//    bit 0 = une attente de RAM, bits 3-2 = 0, 1 ou 2 attentes de ROM. [C] TOS 4.04 le lit deux fois dès
//    $E00034. Avant cette lecture les attentes sont indéterminées. NeoST ne les fait pas varier.
uint8_t Bus::rdFalconCfg(uint32_t a) {
    if (a == 0xFF8006)
        return uint8_t((unsigned(falconMonitorType()) << 6) |
                       (ram.size() == (14u << 20) ? 0x26 : ram.size() == (1u << 20) ? 0x06 : 0x16));
    return falconBusControl_;
}
void Bus::wrFalconCfg(uint32_t a, uint8_t v) {
    if (a == 0xFF8006) return;
    if ((falconBusControl_ ^ v) & 0x28) ioFaultBuilt_ = false;
    falconBusControl_ = v;
    if (cpu) cpu->setBusSpeed(v & 1);
}
// Crossbar : matrice, DMA son, codec et GPIO ([C] TOS 4.04 $E0003E initialise la
// direction GPIO). Les octets que la puce ne décode pas (Crossbar::decodes) retombent
// sur la GLUE ; la carte des bus errors (buildIoFault) les a déjà filtrés.
bool Bus::claimsCrossbar(uint32_t a) const {
    return crossbar && machineHasCrossbar(machine) && Crossbar::decodes(a);
}
uint8_t Bus::rdCrossbar(uint32_t a) {
    const uint8_t v = crossbar->read8(a);
    if (cpu) cpu->updateIpl();
    return v;
}
void Bus::wrCrossbar(uint32_t a, uint8_t v) {
    if (falconTrace.active()) falconTrace.event(neost::FalconTrace::Dma, neost::FalconTrace::RegisterWrite, cpu->busClockNow(), a, v);
    crossbar->write8(a, v);
    if (cpu) cpu->updateIpl();
}
uint8_t Bus::rdFalconNvram(uint32_t a) {
    // [B] Service Guide C303062-001 § 2.1.7 : « The first word is a write-only port used to
    // set the real-time clock chip address ». [F] Valeur relue : $FF, comme le TT de NeoST
    // (bus non piloté). Tranché par : une lecture de $FF8961 sur le fer.
    return a == 0xFF8961 ? 0xFF : falconNvram_.read(rtc);
}
void Bus::wrFalconNvram(uint32_t a, uint8_t v) {
    if (a == 0xFF8961) falconNvram_.select(v); else falconNvram_.write(v, rtc);
}
// VIDEL : toute la plage du Shifter et la palette Falcon (lot A, core/Videl.cpp). La
// taille de l'accès sert à la réplication des écritures d'octet dans la palette ST.
uint8_t Bus::rdVidel(uint32_t a) { return videl().read8(a); }
void Bus::wrVidel(uint32_t a, uint8_t v) {
    if (falconTrace.active())
        falconTrace.event(neost::FalconTrace::Videl, neost::FalconTrace::RegisterWrite, cpu->busClockNow(), a, (ioAccessWidth_ << 8) | v);
    videl().write8(a, v, ioAccessWidth_);
}
// Port hôte du DSP56001 : un octet par registre (lot B2, Machine::syncDsp).
uint8_t Bus::rdDsp(uint32_t a) {
    if (dspSync) dspSync();
    const uint8_t v = dsp->hostRead8(a & 7);
    if (falconTrace.active()) falconTrace.event(neost::FalconTrace::Dsp, neost::FalconTrace::DspHostRead, cpu->busClockNow(), a, v);
    if (dspHostChanged) dspHostChanged();
    return v;
}
void Bus::wrDsp(uint32_t a, uint8_t v) {
    if (dspSync) dspSync();
    if (falconTrace.active()) falconTrace.event(neost::FalconTrace::Dsp, neost::FalconTrace::DspHostWrite, cpu->busClockNow(), a, v);
    dsp->hostWrite8(a & 7, v);
    if (dspHostChanged) dspHostChanged();
}

// -----------------------------------------------------------------------------
//  LA TABLE. L'ordre des lignes suit l'ancienne chaîne de `if` — mais il n'est
//  plus SIGNIFIANT : les plages sont DISJOINTES pour chaque profil (deux lignes ne se
//  recouvrent que si leurs masques de machines sont disjoints), vérifié par
//  Bus::mmioTableDisjoint(), appelé depuis tests/selftest_logic.cpp. Une ligne
//  ajoutée qui chevaucherait une autre fait rougir le palier `fast` en nommant
//  les deux coupables — au lieu de dépendre en silence de sa position.
// -----------------------------------------------------------------------------
const Bus::MmioSlot* Bus::mmioTable(std::size_t& count) {
    using M = MachineType;
    constexpr uint8_t ALL = kAllMachines;
    constexpr uint8_t FALCON = mbit(M::Falcon);
    static const MmioSlot kSlots[] = {
        { stmap::SHIFTER_BASE, stmap::SHIFTER_END,          uint8_t(ALL & ~FALCON),
                                                                 &Bus::claimsShifter,  &Bus::rdShifter, &Bus::wrShifter, "shifter"   },
        { stmap::PSG_BASE,     stmap::PSG_BASE + 0xFF,      ALL, &Bus::claimsPsg,      &Bus::rdPsg,     &Bus::wrPsg,     "ym2149"    },
        { stmap::DMA_FDC_BASE, stmap::DMA_FDC_BASE + 0x0F,  ALL, &Bus::claimsFdc,      &Bus::rdFdc,     &Bus::wrFdc,     "fdc/dma"   },
        { stmap::DMASND_BASE,  stmap::DMASND_END - 1,       uint8_t(mbit(M::Ste) | mbit(M::MegaSte) | mbit(M::Tt)),
                                                                 &Bus::claimsDmaSnd,   &Bus::rdDmaSnd,  &Bus::wrDmaSnd,  "dmasound"  },
        { 0xFF8A00,            0xFF8A3F,                    uint8_t(mbit(M::MegaSt) | mbit(M::Ste) | mbit(M::MegaSte) | FALCON),
                                                                 &Bus::claimsBlitter,  &Bus::rdBlitter, &Bus::wrBlitter, "blitter"   },
        { 0xFF8C80,            0xFF8C87,                    uint8_t(mbit(M::MegaSte) | mbit(M::Tt) | FALCON),
                                                                 &Bus::claimsScc,      &Bus::rdScc,     &Bus::wrScc,     "scc"       },
        { 0xFF8E01,            0xFF8E0F,                    uint8_t(mbit(M::MegaSte) | mbit(M::Tt)),
                                                                 &Bus::claimsScu,      &Bus::rdScu,     &Bus::wrScu,     "scu"       },
        { 0xFF8E21,            0xFF8E21,                    mbit(M::MegaSte), &Bus::claimsMsteCtrl, &Bus::rdMsteCtl, &Bus::wrMsteCtl, "mste-cache"},
        { 0xFF9200,            0xFF9223,                    uint8_t(mbit(M::Ste) | mbit(M::MegaSte) | FALCON),
                                                                 &Bus::claimsStePads,  &Bus::rdStePads, &Bus::wrStePads, "stepads"   },
        { stmap::MFP_BASE,     stmap::MFP_BASE + 0x3F,      ALL, &Bus::claimsMfp,      &Bus::rdMfp,     &Bus::wrMfp,     "mfp"       },
        { 0xFFFA80u,          0xFFFABFu,                  mbit(M::Tt), &Bus::claimsMfpTt, &Bus::rdMfp,  &Bus::wrMfp,     "tt-mfp"    },
        { Fpu::BASE,           Fpu::END - 1,                mbit(M::MegaSt) | mbit(M::MegaSte), &Bus::claimsFpu, &Bus::rdFpu, &Bus::wrFpu,     "fpu"       },
        { stmap::ACIA_BASE,    stmap::ACIA_BASE + 3,        ALL, &Bus::claimsIkbd,     &Bus::rdIkbd,    &Bus::wrIkbd,    "acia-ikbd" },
        { 0xFFFC04,            0xFFFC07,                    ALL, &Bus::claimsMidi,     &Bus::rdMidi,    &Bus::wrMidi,    "acia-midi" },
        { 0xFFFC21,            0xFFFC3F,                    uint8_t(mbit(M::MegaSt) | mbit(M::MegaSte)),
                                                                 &Bus::claimsRtc,      &Bus::rdRtc,     &Bus::wrRtc,     "rtc"       },
        // Falcon030. Le VIDEL remplace le Shifter sur toute sa plage, compteurs et
        // registres de timing compris ($FF8200-$FF82FF), et porte la palette Falcon.
        { 0xFF8006,            0xFF8007,                    FALCON, &Bus::claimsFalcon, &Bus::rdFalconCfg, &Bus::wrFalconCfg, "falcon-cfg" },
        { 0xFF8200,            0xFF82FF,                    FALCON, &Bus::claimsFalcon, &Bus::rdVidel,     &Bus::wrVidel,     "videl"      },
        { 0xFF8900,            0xFF8943,                    FALCON, &Bus::claimsCrossbar, &Bus::rdCrossbar, &Bus::wrCrossbar, "crossbar" },
        { 0xFF8961,            0xFF8963,                    FALCON, &Bus::claimsFalconNvram, &Bus::rdFalconNvram, &Bus::wrFalconNvram, "nvram" },
        { 0xFF9800,            0xFF9BFF,                    FALCON, &Bus::claimsFalcon, &Bus::rdVidel,     &Bus::wrVidel,     "videl-palette" },
        { 0xFFA200,            0xFFA207,                    FALCON, &Bus::claimsDsp,    &Bus::rdDsp,       &Bus::wrDsp,       "dsp"        },
    };
    count = sizeof(kSlots) / sizeof(kSlots[0]);
    return kSlots;
}

std::size_t Bus::mmioTableSize() { std::size_t n = 0; mmioTable(n); return n; }

std::vector<Bus::MmioRange> Bus::mmioRanges() {
    std::size_t n = 0;
    const MmioSlot* t = mmioTable(n);
    std::vector<MmioRange> v;
    v.reserve(n);
    for (std::size_t i = 0; i < n; ++i) v.push_back({t[i].lo, t[i].hi, t[i].name});
    return v;
}

bool Bus::mmioTableDisjoint(const char** a, const char** b) {
    std::size_t n = 0;
    const MmioSlot* t = mmioTable(n);
    // L'index de mmioSlotFor range un rang de ligne sur un octet, 0xFF voulant dire « aucune ».
    if (n >= 0xFF) { if (a) *a = "mmio-index"; if (b) *b = "table too large"; return false; }
    for (std::size_t i = 0; i < n; ++i) {
        if (t[i].lo > t[i].hi || !t[i].machines) { if (a) *a = t[i].name; if (b) *b = t[i].name; return false; }
        for (std::size_t j = i + 1; j < n; ++j)
            if (t[i].lo <= t[j].hi && t[j].lo <= t[i].hi && (t[i].machines & t[j].machines)) {
                if (a) *a = t[i].name;
                if (b) *b = t[j].name;
                return false;
            }
    }
    return true;
}

const Bus::MmioSlot* Bus::mmioSlotFor(uint32_t addr) const {
    std::size_t n = 0;
    const MmioSlot* t = mmioTable(n);
    const uint8_t m = mbit(machine);
    if (addr >= kMmioIndexBase && addr <= 0xFFFFFFu) {
        if (mmioIndexMachines_ != m) {
            mmioIndex_.assign(0x1000000u - kMmioIndexBase, 0xFF);
            for (std::size_t i = n; i-- > 0; )             // la première ligne l'emporte
                if (t[i].machines & m)
                    for (uint32_t a = std::max(t[i].lo, kMmioIndexBase); a <= t[i].hi; ++a)
                        mmioIndex_[a - kMmioIndexBase] = uint8_t(i);
            mmioIndexMachines_ = m;
        }
        const uint8_t i = mmioIndex_[addr - kMmioIndexBase];
        if (i == 0xFF) return nullptr;
        return (this->*(t[i].claims))(addr) ? &t[i] : nullptr;
    }
    for (std::size_t i = 0; i < n; ++i)
        if (addr >= t[i].lo && addr <= t[i].hi && (t[i].machines & m) && (this->*(t[i].claims))(addr)) return &t[i];
    return nullptr;
}

// $FFFC08-$FFFDFF : ni /DTACK ni bus error, un cycle /VPA. Le 68000 attend l'E-clock comme pour l'ACIA,
// que l'adresse porte une puce (l'horloge RP5C15 des Mega) ou rien.
// STE — [B] ST-4081 feuille 3, P3083 : /VPA sur tout $FFFC00-$FFFDFF. [B] Vecteurs de test d'Atari pour la même puce
//     (COMB.PRN, sha256 0b673f09…) : $FFFC00 à $FFFD00 donnent /VPA = 0 et /DTACK = 1, $FFFE00 non.
// Mega STE — [B] schéma rév. 2 (sha256 db281030…) f. 5 : même GSTMCU (U501), qui sélectionne l'horloge ; mêmes vecteurs,
//     $FFFC20 : /RTCCS = 0, /VPA = 0, /DTACK = 1. /VPA y vient de la PAL U407 (CLKCTL16, sha256 5c387199…).
// Mega ST — [B] schéma C100166 rév. 9 f. 1 : la PAL de l'horloge (U37) ne sort que /RTCWR, /RTCRD et /RTCCS, et reçoit
//     /VMA en broche 3 ; le 68000 n'abaisse /VMA que dans un cycle /VPA (M68000UM Rev. 8, annexe B).
//     [F] Le reste de la plage sur ST et Mega ST : [A] il ne faute pas, mais rien ne dit si le GLUE rend /VPA ou /DTACK.
//     Tranché par la netlist du GLUE.
// Un cycle bus = un octet seul, ou l'octet pair d'un mot. Pas pour le blitter (pas de VPA).
void Bus::vpaCycleWait(uint32_t addr) {
    if (!cpu || blitterMasterAccess || addr < 0xFFFC08 || addr > 0xFFFDFF) return;
    const bool rtcOfMegaSt = machine == MachineType::MegaSt && addr >= 0xFFFC20 && addr <= 0xFFFC3F;
    if (!machineIsSte(machine) && !rtcOfMegaSt) return;
    if ((addr & 1) && ioAccessWidth() != 1) return;
    cpu->addAciaWaitCycles();
}

// État propre au Falcon (section « falcon-bus » de Machine::serializeState) : registre de
// contrôle du bus $FF8007, DS1287 et VIDEL. $FF8006 n'a pas d'état : il relit les straps
// (moniteur, RAM, DIP), contrôlés par l'en-tête. La vitesse du 68030 (bit 0 de $FF8007)
// est portée par l'état du CPU (Cpu68k::serialize, cpuMul).
void Bus::serializeFalcon(StateArchive& ar, bool hasVidelFetch) {
    ar(falconBusControl_);
    falconNvram_.serialize(ar);
    videl().serialize(ar, hasVidelFetch);
    // Le bit 5 choisit la carte des bus errors (mode compatible) : à rebâtir.
    if (ar.loading()) ioFaultBuilt_ = false;
}

void Bus::resetFalconIo(bool cold) {
    // [B] Schéma Falcon030 rév. A feuille 2 : RESET du DS1287 (U64, broche 18) sur le RC
    // de mise sous tension, pas sur le reset système ; le bouton reset n'y touche pas.
    if (cold) {
        falconNvram_.reset();
        dfbControl_ = 0xFD;
        dfbSpiControl_ = 3;
    }
    dfbSpiDone_ = 0;
    // La NVRAM de mise sous tension ne dépend plus du moniteur ni de la région de la ROM :
    // TOS 4.0x y ajuste lui-même le mode (cf. FalconNvram::factoryImage).
    ioFaultBuilt_ = false;
    // Bit 6 (démarrage à chaud) : TOS le pose une fois la mémoire validée et le relit
    // au reset suivant pour sauter le test mémoire ([C] TOS 4.04 $E00094).
    // [D] Netlist du COMBEL (ijor, sources : docs/COMBEL_NETLIST.md @ v0.1), simulée : /RESET seul rend
    //     $40 après $FF, /POR avec /RESET rend $00. Tous les autres bits tombent, bit 5 compris :
    //     le Falcon part à 8 MHz et en mode de bus STE ; [C] TOS 4.04 $E0008E pose $25 aussitôt.
    //     Hatari stMemory.c:291-296 @ a03cd7c3 part bit 5 à 1 : écart voulu.
    ioFaultBuilt_ = false;                       // la carte dépend des bits 3 et 5
    falconBusControl_ = uint8_t(cold ? 0 : (falconBusControl_ & 0x40));
    // [F] /RESET remet les registres du VIDEL à zéro ; la palette survit (cf. Videl::reset).
    videl_.reset();
}


void Bus::resetTtIo() {
    ttVideoMode_.fill(0);
    ttPalette_.fill(0);
    resetTtSccDma();
    ttScsi.reset();
    ttScsi.syncIrq(*this);
}

// [B] Atari TT030 Hardware Reference Manual, juin 1990, §V, « DMA SCC » :
// pointeur et décompte sur les octets impairs, résidu dans les mots
// $FF8C10/12, direction, armement, fin de compte et erreur bus dans $FF8C15.
namespace {
constexpr uint8_t kSccDmaTransmit = 0x01;
constexpr uint8_t kSccDmaEnable = 0x02;
constexpr uint8_t kSccDmaComplete = 0x40;
constexpr uint8_t kSccDmaError = 0x80;
constexpr uint8_t kSccDmaStatus = kSccDmaComplete | kSccDmaError;
}

void Bus::syncTtSccDmaIrq() {
    // [B] Atari TT030/32 C301762-001 feuilles 6/9 et manuel §V : XDMAIRQ
    // rejoint GPIP2 du deuxième MFP, actif bas.
    if (mfpTt && mfpTt->setTtGpipLine(2, !(ttSccDmaControl_ & kSccDmaStatus)) && cpu)
        cpu->updateIpl();
}

void Bus::resetTtSccDma() {
    ttSccDmaAddress_ = ttSccDmaCount_ = 0;
    ttSccDmaControl_ = ttSccDmaLanes_ = 0;
    ttSccDmaResidue_.fill(0);
    syncTtSccDmaIrq();
}

uint8_t Bus::readTtSccDma(uint32_t addr) {
    const unsigned reg = addr - 0xFF8C00u;
    if (reg < 16) {
        if (!(reg & 1)) return 0;
        const uint32_t value = reg < 8 ? ttSccDmaAddress_ : ttSccDmaCount_;
        return uint8_t(value >> (24 - (reg & 6) * 4));
    }
    if (reg < 20) return ttSccDmaResidue_[reg - 16];
    if (reg != 21) return 0;
    const uint8_t control = ttSccDmaControl_;
    ttSccDmaControl_ &= ~kSccDmaStatus;
    syncTtSccDmaIrq();
    return control;
}

void Bus::writeTtSccDma(uint32_t addr, uint8_t value) {
    const unsigned reg = addr - 0xFF8C00u;
    if (reg < 16 && (reg & 1)) {
        uint32_t& word = reg < 8 ? ttSccDmaAddress_ : ttSccDmaCount_;
        const unsigned shift = 24 - (reg & 6) * 4;
        word = (word & ~(0xFFu << shift)) | (uint32_t(value) << shift);
        if (reg < 8) ttSccDmaLanes_ = 0;
    } else if (reg == 21) {
        const uint8_t oldControl = ttSccDmaControl_;
        ttSccDmaControl_ = (oldControl & kSccDmaStatus) |
                           (value & (kSccDmaTransmit | kSccDmaEnable));
        if ((oldControl ^ value) & kSccDmaTransmit) ttSccDmaLanes_ = 0;
        runTtSccDma();
    }
}

void Bus::runTtSccDma() {
    if (machine != MachineType::Tt || !scc || !(ttSccDmaControl_ & kSccDmaEnable)) return;
    // [B] TT030/32 C301762-001 feuille 9 : XSCCRQ est relié uniquement à
    // W/REQ A de l'U902. Le DMAC ne voit pas W/REQ B ni DTR/REQ.
    const bool transmit = (ttSccDmaControl_ & kSccDmaTransmit) != 0;
    // [B] Field Service Manual C302483-001 §2.2.7.1 : assemblage en mots
    // longs via le DCU. [F] Service dans le même cycle que le /REQ. Les
    // créneaux d'arbitrage et le deuxième long mot du DCU restent à dater.
    // Octroi du bus au DMAC rééchantillonné par les reprises ECO 1322/1323 : cf. TtScsi::runDma.
    for (int i = 0; i < 3 && ttSccDmaCount_ && scc->dmaRequestA(transmit); ++i) {
        uint8_t* byte = hostRamPtr(ttSccDmaAddress_, 1);
        if (!byte) {
            ttSccDmaControl_ = (ttSccDmaControl_ & ~kSccDmaEnable) | kSccDmaError;
            break;
        }
        // Carte de chaleur : transfert par pointeur → Master/hôte. En réception,
        // l'octet n'atteint la RAM qu'au vidage du long mot (lane 3) ; on date
        // l'octet visé, sens compris, à chaque service.
        if (heat_) heatNoteHostRange(ttSccDmaAddress_, 1, !transmit, HeatMap::Source::Host);
        if (transmit) {
            scc->write8(0xFF8C83u, *byte);
        } else {
            const unsigned lane = ttSccDmaAddress_ & 3;
            ttSccDmaResidue_[lane] = scc->read8(0xFF8C83u);
            ttSccDmaLanes_ |= uint8_t(1u << lane);
            if (lane == 3) {
                for (unsigned n = 0; n < 4; ++n)
                    if (ttSccDmaLanes_ & (1u << n))
                        byte[static_cast<int>(n) - static_cast<int>(lane)] = ttSccDmaResidue_[n];
                ttSccDmaLanes_ = 0;
            }
        }
        ++ttSccDmaAddress_;
        if (--ttSccDmaCount_ == 0)
            ttSccDmaControl_ = (ttSccDmaControl_ & ~kSccDmaEnable) | kSccDmaComplete;
    }
    syncTtSccDmaIrq();
}

void Bus::syncTtPaletteToSt(unsigned index) {
    if (!shifter) return;
    const unsigned bank = ttVideoMode() & 15;
    const uint16_t tt = ttVideoPalette(static_cast<uint8_t>(bank * 16 + index));
    shifter->palette[index] = uint16_t(((tt & 0xEEE) >> 1) | ((tt & 0x111) << 3));
}

// Blocs décodés ci-dessous hors de la table MMIO (cf. Bus.hpp machineIoBlocks).
// Chaque ligne reprend une condition de mmioRead8/mmioWrite8 ; les grades sont
// ceux des sources que ce décodage cite déjà.
std::vector<Bus::IoBlock> Bus::machineIoBlocks() const {
    std::vector<IoBlock> v;
    if (machine == MachineType::Tt) {
        // [B] Atari TT030 Hardware Reference Manual, juin 1990, §III.8.1 et §V :
        //     registre de mode vidéo TT et 256 couleurs de la palette TT.
        v.push_back({0xFF8262u, 0xFF8263u, "tt-video", "TT video mode (shift mode, bank)"});
        v.push_back({0xFF8400u, 0xFF85FFu, "tt-palette", "TT palette (256 colours)"});
        // [B] Atari TT030 Hardware Reference Manual, juin 1990, § V, p. 22 et 25 du PDF
        //     (relu par OCR le 2026-12-04) : « 8700-8715 OB SCSI DMA control »,
        //     « 8780-878F OB SCSI controller ».
        v.push_back({0xFF8700u, 0xFF8715u, "scsi-dma", "TT SCSI DMA"});
        v.push_back({0xFF8780u, 0xFF878Fu, "scsi", "TT SCSI NCR 5380"});
        // [B] Atari TT030 Hardware Reference Manual, juin 1990, §II.7 et VI : MC146818A.
        v.push_back({0xFF8961u, 0xFF8961u, "tt-rtc", "TT real-time clock (MC146818A) index"});
        v.push_back({0xFF8963u, 0xFF8963u, "tt-rtc", "TT real-time clock (MC146818A) data"});
        // [B] Atari TT030 Hardware Reference Manual, juin 1990, §V, « DMA SCC ».
        v.push_back({0xFF8C00u, 0xFF8C15u, "scc-dma", "TT SCC DMA"});
        // [B] Atari TT030/32 C301762-001 (7 mai 1990), feuille 2 : J203-7 vers D30 (cf. mmioRead8).
        v.push_back({0xFF9200u, 0xFF9201u, "dip", "TT configuration switches"});
    } else if (machine == MachineType::Falcon) {
        // Le reste du Falcon (configuration, VIDEL, GPIO, NVRAM, palette, DSP) est dans
        // la table. Restent ici les DIP lus dans la plage des pads.
        // [D] Hatari src/ioMemTabFalcon.c:171-174 @ 36a8acf0, DIP par défaut.
        v.push_back({0xFF9200u, 0xFF9200u, "dip", "Falcon DIP switches"});
    } else if (machine == MachineType::Ste) {
        // [B] netlist Atari du 4081 (archive ASIC de C. Zietz, 4081P10, bascule
        //     GAMECART) : bit 0 de l'octet pair, cf. gameCart et mmioRead8.
        v.push_back({0xFF9000u, 0xFF9000u, "gamecart", "STE cartridge relocation (GAMECART)"});
    }
    return v;
}

uint8_t Bus::mmioRead8(uint32_t addr) {
    if (machine == MachineType::Tt) {
        // [B] Atari TT030 Hardware Reference Manual § II.7 : adresse en écriture seule.
        if (addr == 0xFF8961u) return 0xFF;
        if (addr == 0xFF8963u) {
            const uint8_t value = ttRtc_.read();
            if (cpu) cpu->updateIpl();
            return value;
        }
        if ((addr >= 0xFF8700u && addr <= 0xFF8715u) ||
            (addr >= 0xFF8780u && addr <= 0xFF878Fu)) return ttScsi.read(*this, addr);
        if (addr >= 0xFF8400u && addr < 0xFF8600u) return ttPalette_[addr - 0xFF8400u];
        if (addr == 0xFF8262u || addr == 0xFF8263u) return ttVideoMode_[addr & 1];
        if (addr >= 0xFF8C00u && addr <= 0xFF8C15u) return readTtSccDma(addr);
        // [B] Atari TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…),
        // feuille 2 : J203-7 actif bas via U207 vers D30. Kit C302563-001, installation : ON
        // pour 1,44 Mo. [B] Atari Microsystems, « Sub Assy. Drawing, TT030 32 Mhz » CA400961
        // rév. K (5/16/91, SHA-256 8b64d7d5…), note 4 : lecteur 1 Mo = interrupteurs 1-8 sur OFF ; lecteur 2 Mo = interrupteur 7 sur ON.
        if (addr == 0xFF9200u) return ttHdFloppy_ ? 0xBF : 0xFF;
        if (addr == 0xFF9201u) return 0;
    }
    if (const MmioSlot* s = mmioSlotFor(addr)) return (this->*(s->read))(addr);
    vpaCycleWait(addr);
    if (machine == MachineType::Ste) {
        // $FF8001 : quatre bascules ID0-3 relues sur IDB0-3, IDB4-7 à VSS (netlist
        // REGISTER.PIN du 4081) — le haut de l'octet relit 0.
        if (addr == 0xFF8001 && glue) return uint8_t(glue->read8(addr) & 0x0F);
    }
    // $FF9000 : IDB8 = GAMECART, IDB9 = VSS ; IDB10-15 non pilotés (bus flottant, rendu $FF comme le reste du vide MMIO).
    if (addr == 0xFF9000 && hasGameCart()) return uint8_t(0xFC | (gameCart ? 1 : 0));
    if (glue) return glue->read8(addr);   // MMU et reste du MMIO
    return 0xFF;
}

void Bus::mmioWrite8(uint32_t addr, uint8_t v) {
    if (machine == MachineType::Tt) {
        if (addr == 0xFF8961u) { ttRtc_.select(v); return; }
        if (addr == 0xFF8963u) {
            ttRtc_.write(v);
            if (cpu) cpu->updateIpl();
            return;
        }
        if ((addr >= 0xFF8700u && addr <= 0xFF8715u) ||
            (addr >= 0xFF8780u && addr <= 0xFF878Fu)) {
            ttScsi.write(*this, addr, v);
            return;
        }
        if (addr >= 0xFF8400u && addr < 0xFF8600u) {
            if (shifter) shifter->beforeTtPaletteChange();
            ttPalette_[addr - 0xFF8400u] = (addr & 1) ? v : v & 0x0F;
            const unsigned index = (addr - 0xFF8400u) / 2;
            if (index / 16 == (ttVideoMode() & 15u))
                syncTtPaletteToSt(index % 16);
            return;
        }
        if (addr >= 0xFF8C00u && addr <= 0xFF8C15u) { writeTtSccDma(addr, v); return; }
        if (addr == 0xFF8262u || addr == 0xFF8263u) {
            if (shifter) shifter->beforeTtPaletteChange();
            v &= addr == 0xFF8262u ? 0x97 : 0x0F;
            const bool bankChanged = addr == 0xFF8263u && ttVideoMode_[1] != v;
            ttVideoMode_[addr & 1] = v;
            if (addr == 0xFF8262u && (v & 7) <= 2 && shifter)
                shifter->write8(0xFF8260u, v & 7);
            if (bankChanged)
                for (unsigned index = 0; index < 16; ++index) syncTtPaletteToSt(index);
            return;
        }
        if (addr == 0xFF9200u || addr == 0xFF9201u) return;
    }
    if (const MmioSlot* s = mmioSlotFor(addr)) { (this->*(s->write))(addr, v); return; }
    vpaCycleWait(addr);
    if (addr == 0xFF9000 && hasGameCart()) { gameCart = v & 1; return; }
    if (glue) glue->write8(addr, v);
}

// A23 : primitive unique du vol de cycles bus — voir la déclaration (Bus.hpp) pour
// l'invariant (stall CPU toujours, crédit ordonnanceur HORS quantum seulement).
void Bus::stealBusCycles(Scheduler* sched, int n) {
    if (n <= 0 || !cpu) return;
    cpu->addBusWaitCycles(n);
    if (sched && !cpu->inRun()) sched->addStolenCycles(n);
}
