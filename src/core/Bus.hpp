// =============================================================================
//  Bus.hpp — Le bus de données / Memory Map de l'Atari ST
//
//  Philosophie NeoST : ce fichier EST la carte mère vue par le 68000. Toute
//  lecture/écriture du CPU transite ici puis est aiguillée vers la RAM, la ROM
//  (TOS) ou un composant MMIO (Shifter, PSG, GLUE...). Rien n'est caché.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include "core/MachineType.hpp"
// Glue.hpp est inclus (et non seulement déclaré) pour que le CHEMIN CHAUD du bus
// puisse lire `glue->memConfig_` en ligne — cf. mmuFastLimit(). C'est un en-tête
// autonome de 30 lignes sans dépendance : aucun cycle d'inclusion possible.
#include "core/MmuGlue.hpp"
#include "core/HeatMap.hpp"
#include "io/Fpu.hpp"
#include "io/FalconNvram.hpp"
#include "core/Videl.hpp"
#include "core/FalconTrace.hpp"
#include "io/TtRtc.hpp"
#include "io/Scu.hpp"
#include "io/Nova.hpp"
#include "io/StePads.hpp"
#include "io/TtScsi.hpp"
#include <cstdint>
#include <cstddef>
#include <functional>
#include <string>
#include <vector>
#include <array>
#include <algorithm>

class Shifter;
class YM2149;
class Mfp;
class Ikbd;
class Fdc;
class Cpu68k;
class DmaSound;
class Blitter;
class Rtc;
class MidiAcia;
class GemdosHd;
class Scc;
class Ne2000;
class Isp1160;
class Scheduler;
class Dsp56001;
class Crossbar;
#include "core/CartDevice.hpp"

// Contrôleur IDE du Falcon vu par le Bus ($F00000-$F0003F, lot D). Le Bus ne sait
// que router ; l'objet qui l'implémente répond aux octets de la plage.
class FalconIdePort {
public:
    virtual uint8_t ideRead8(uint32_t addr) = 0;
    virtual void ideWrite8(uint32_t addr, uint8_t v) = 0;
protected:
    ~FalconIdePort() = default;
};
// -----------------------------------------------------------------------------
//  Plan mémoire de l'Atari ST (bus d'adresses 24 bits → 16 Mo adressables).
//  Les constantes documentent le POURQUOI de chaque zone.
// -----------------------------------------------------------------------------
namespace stmap {
    // $000000-$0007FF : variables système + table des vecteurs d'exception.
    // C'est de la RAM, mais protégée en écriture en mode superviseur par le MMU
    // une fois le boot terminé (on ne modélise pas la protection ici).
    constexpr uint32_t VECTORS_END   = 0x000800;

    // La RAM ST commence à $000000. Taille selon la config (512 Ko à 4 Mo).
    constexpr uint32_t RAM_BASE       = 0x000000;

    // ROM TOS. Deux emplacements historiques selon la version :
    //  - $FC0000 : TOS 1.00-1.02, 192 Ko répartis sur 6 puces (ST d'origine).
    //  - $E00000 : TOS >= 1.04 ("Rainbow"), 256 Ko (STE, Mega STE...).
    // Le 68000 démarre en lisant SSP/PC à $0 ; voir bootOverlay ci-dessous.
    constexpr uint32_t ROM_FC0000     = 0xFC0000;
    constexpr uint32_t ROM_E00000     = 0xE00000;

    // $FA0000-$FBFFFF : port cartouche (128 Ko max). Au reset, TOS/EmuTOS y lit
    // un long word à $FA0000 : magic $FA52235F → cartouche de DIAGNOSTIC (le CPU
    // saute aussitôt en $FA0004, avant même l'init RAM) ; magic $ABCDEF42 →
    // cartouche applicative classique (lancée après l'init du TOS). NeoST n'a qu'à
    // exposer la ROM cartouche ici : c'est le TOS qui détecte le magic et amorce.
    constexpr uint32_t CART_BASE      = 0xFA0000;
    constexpr uint32_t CART_END       = 0xFC0000; // exclu : $FA0000..$FBFFFF (128 Ko)

    // $FF8000-$FFFFFF : espace des registres matériels (MMIO).
    constexpr uint32_t MMIO_BASE      = 0xFF8000;

    // Décodage MMIO par puce (bornes basses, cf. dispatch dans Bus.cpp) :
    constexpr uint32_t MMU_CONFIG     = 0xFF8001; // config mémoire (banques)
    constexpr uint32_t SHIFTER_BASE   = 0xFF8200; // vidéo : base, palette, rés.
    constexpr uint32_t SHIFTER_END    = 0xFF827F; // inclut scroll fin STE ($FF8264/65), linewidth ($FF820F)…
    constexpr uint32_t DMA_FDC_BASE   = 0xFF8600; // disquette / DMA
    constexpr uint32_t PSG_BASE       = 0xFF8800; // YM2149 (son)
    constexpr uint32_t DMASND_BASE    = 0xFF8900; // son DMA STE ($FF8900-$FF8925)
    constexpr uint32_t DMASND_END     = 0xFF8940;
    constexpr uint32_t MFP_BASE       = 0xFFFA00; // MFP 68901 (timers/IRQ)
    constexpr uint32_t ACIA_BASE      = 0xFFFC00; // clavier (IKBD) / MIDI

    constexpr uint32_t ADDR_MASK      = 0x00FFFFFF; // 24 bits utiles
}

class StateArchive;

class Bus {
public:
    explicit Bus(std::size_t ramBytes = 512u * 1024u, MachineType profile = MachineType::Ste);

    static constexpr uint32_t kTtRamBase = 0x01000000u;
    // Falcon030 : 24 bits. [B] SG C303062-001 schéma rév. L (8/06/93, SHA-256 05c2d222…) f. 12 (p. PDF 166) : A31-A24
    //     (br. 23-32) du 68030 U55 non reliés ; seuls ADDR0-23 vont sur la carte.
    uint32_t addressMask() const { return wide32() ? 0xFFFFFFFFu : stmap::ADDR_MASK; }
    // Espace d'adresses de 32 bits vu du processeur, avec RAM rapide (« TT-RAM ») en
    // $01000000 : le TT030, et le Falcon à 68040 générique (setFalcon040, expérimental).
    // Falcon à 68040 : la carte mère (24 bits) reste en $00xxxxxx et en image $FFxxxxxx,
    // la RAM rapide en $01000000+, le reste en erreur de bus, la forme du TT.
    //   [D] Hatari src/cpu/memory.c:1743-1770 et 1833-1851 @ 36a8acf0 : en 32 bits, TT-RAM
    //   en $01000000, $01000000-$7FFFFFFF en erreur de bus hors TT-RAM, $00xxxxxx recopié
    //   en $FFxxxxxx, pour le TT comme pour le Falcon.
    //   [B] R. Czuba, CT60 Hardware Guide Rév. 5.2 (2004, SHA-256 fbc6dfac…, R1 de
    //   ttf-notes/r9) : sur une carte réelle (68060), carte mère en $00000000 et en image
    //   $FF000000 « FALCON 24-Bit SHADOW », SDRAM en $01000000.
    //   Choix de NeoST : le reste de l'espace d'une carte « générique » (E/S propres, slot) est vide,
    //   erreur de bus.
    bool wide32() const {
        return machine == MachineType::Tt || falconFastRam();
    }
    void setFalcon040(bool on) { setFalconCpu(on ? FalconCpu::Mc68040 : FalconCpu::Mc68030); }
    void setFalconCpu(FalconCpu cpu) { falconCpu_ = cpu; ioFaultBuilt_ = false; }
    bool falconDfb1() const { return machine == MachineType::Falcon && falconCpu_ == FalconCpu::Dfb1; }
    bool falconFastRam() const { return falconDfb1() || falcon040(); }
    bool falcon040() const { return falconCpuIs040(falconCpu_) && machine == MachineType::Falcon; }
    // [B] Atari TT030 Hardware Reference Manual, juin 1990, §V :
    // « ST Compatible Image » est décodée aux bases $00000000 et $FF000000.
    uint32_t normalizeAddress(uint32_t addr) const {
        if (falconDfb1() && addr >= kTtRamBase) {
            // dfb1r5.v : A27..24 choisissent le bus local. A31..28 sont
            // ignorées sauf pour le registre de la carte (comparateur complet).
            const unsigned bank = (addr >> 24) & 15u;
            if (bank == 0 || bank == 15) {
                const uint32_t low = addr & stmap::ADDR_MASK;
                if ((low & ~15u) == 0xF1DFB0u) return addr; // trou sur la carte mère
                return low;
            }
            const uint32_t size = uint32_t(ttRam.size());
            if (!size) return addr;
            if ((size == (64u << 20) && (bank & 7) == 5) ||
                (size == (128u << 20) && bank == 9)) return kTtRamBase + size + (addr & stmap::ADDR_MASK);
            return kTtRamBase + ((addr - kTtRamBase) & (size - 1));
        }
        if (!wide32() || addr >= 0xFF000000u) return addr & stmap::ADDR_MASK;
        return addr;
    }
    uint32_t stRamWindowEnd() const {
        if (machine == MachineType::Tt) return 0xA00000u;
        return machine == MachineType::Falcon ? stmap::ROM_E00000 : 0x400000u;
    }
    uint32_t ramCycleMask() const { return machineHas68030(machine) ? stmap::ADDR_MASK : 0x3FFFFFu; }
    void resetTtIo();
    void setNovaEnabled(bool enabled);
    bool novaEnabled() const { return nova_.enabled(); }
    void resetNova(bool cold = true) { nova_.reset(cold); }
    void serializeNova(StateArchive& ar, bool withLatches = true) { nova_.serialize(ar, withLatches); }
    bool renderNova(std::vector<uint32_t>& pixels, int& width, int& height) const {
        return nova_.render(pixels, width, height);
    }
    void setTtHdFloppy(bool enabled) { ttHdFloppy_ = enabled; }
    bool ttHdFloppy() const { return ttHdFloppy_; }
    void runTtSccDma();
    // 5380 et cibles SCSI (cœur Ncr5380) avec le DMAC du TT. Le Falcon n'en prend que le cœur,
    // derrière le DMA ST (Fdc::attachFalconScsi) : son DMAC reste au repos.
    TtScsi ttScsi;
    // Remise à zéro des registres du Falcon. `cold` : mise sous tension (le bit 6 de
    // $FF8007, démarrage à chaud, retombe) ; sinon bouton reset (il est gardé).
    void resetFalconIo(bool cold = true);
    // $FF8007, DS1287 et VIDEL dans l'état d'un Falcon (cf. Bus.cpp).
    void serializeFalcon(StateArchive& ar, bool hasVidelFetch = true);
    TtRtc& ttRtc() { return ttRtc_; }
    FalconNvram& falconNvram() { return falconNvram_; }
    uint8_t falconBusControl() const { return falconBusControl_; }
    // VIDEL du Falcon : registres $FF8200-$FF82FF et palette $FF9800 (lot A, core/Videl.hpp).
    // Le moniteur suit $FF8006 (falconMonitorType) avant chaque usage.
    Videl& videl() { videl_.setMonitor(Videl::Monitor(falconMonitorType())); return videl_; }
    neost::FalconTrace falconTrace;
    uint16_t ttVideoMode() const { return uint16_t((ttVideoMode_[0] << 8) | ttVideoMode_[1]); }
    uint16_t ttVideoPalette(uint8_t index) const {
        const std::size_t off = std::size_t(index) * 2;
        return uint16_t((ttPalette_[off] << 8) | ttPalette_[off + 1]);
    }
    // Palette ST $FF8240 + 2i (16 mots, format STE Rrrr) telle qu'un programme ST la lit et
    // l'écrit, sans délai d'accès ni effet sur l'ordonnancement : outils du bureau (éditeur
    // de dessin, formats Degas et NEOchrome). ST et STE : registres du Shifter. TT : la banque
    // de palette TT choisie par $FF8263, convertie ([B] TT030 Hardware Reference Manual § V,
    // même conversion que wrShifter). Falcon : registres ST du VIDEL ($FF8240, 12 bits).
    uint16_t stPaletteWord(unsigned index) const;
    void setStPaletteWord(unsigned index, uint16_t st);

    // Save-state : pour l'instant la RAM (le gros bloc). ROM/cartouche NON sérialisées
    // (rechargées depuis leurs fichiers). L'état MMIO complet du Bus viendra ensuite.
    void serialize(StateArchive& ar);

    // Charge une image TOS ; romBase lue dans l'en-tête (os_base, offset 8), la taille
    // en repli (tosImageBase). Refuse une ROM incompatible avec le profil actif.
    bool loadTos(const std::string& path) { return loadTos(path, machine); }
    bool loadTos(const std::string& path, MachineType targetMachine);
    bool loadTosImage(std::vector<uint8_t> image, MachineType targetMachine, const std::string& label);

    // Charge une image de cartouche (port $FA0000, 128 Ko max ; .STC = 4 octets
    // factices + 128 Ko, en-tête sauté) : ROM de
    // diagnostic (Test Kit) ou cartouche applicative. Le TOS détecte le magic
    // et amorce. Renvoie false si le fichier est introuvable ou trop gros.
    bool loadCart(const std::string& path);
    void ejectCart();
    const std::string& mountedCartPath() const { return cartPath_; }
    // La cartouche SYSTÈME GEMDOS est posée en mémoire sans fichier : son chemin doit
    // rester vide pour que GemdosHd::unmount sache qu'elle lui appartient.
    void clearCartPath() { cartPath_.clear(); }

    // -------------------------------------------------------------------------
    //  Accès vus par le CPU. Le 68000 est BIG-ENDIAN ; l'hôte (x86/arm64) est
    //  little-endian. On assemble donc les mots octet par octet : la RAM/ROM
    //  est stockée dans l'ordre natif ST, sans surprise pour le débogueur hexa.
    // -------------------------------------------------------------------------
    //
    //  CHEMIN CHAUD. Le décodage complet (overlay de boot, banques MMU, ROM,
    //  cartouche, MMIO) vit dans les variantes *Slow, hors ligne. Ici on ne traite
    //  que le cas ultra-majoritaire — RAM ordinaire en traduction identité — pour
    //  qu'il s'inline chez l'appelant (Moira, blitter, DMA). Cf. cpuFastLimit().
    //  Carte de chaleur attachée (setHeatSink) : les deux raccourcis sont FERMÉS
    //  (limite RAM nulle, fenêtre ROM vide) et tout passe par les variantes *Slow,
    //  seules à porter le test de la carte. Détachée, aucun test n'est ajouté ici.
    uint8_t read8(uint32_t addr) {
        addr = normalizeAddress(addr);
        // $0-$7 : la GLUE y sert la ROM à TOUTE lecture CPU (cf. read8Slow, rvec) —
        // exclus du chemin rapide, la copie RAM n'est pas ce que lit le 68000.
        if (addr < cpuFastLimit() && addr >= 8) return ram[addr];
        // ROM TOS : deuxième source d'accès en volume — le code du TOS (et du GEM)
        // s'EXÉCUTE depuis la ROM, chaque mot d'opcode passe donc ici. `addr-romBase`
        // en arithmétique non signée : sous romBase le décalage déborde et le test
        // échoue, pas besoin d'une seconde comparaison.
        const uint32_t off = addr - romBase;
        if (off < romFastSize()) return rom[off];
        if (fastRamSpan(addr, 1)) return ttRam[addr - kTtRamBase];   // cf. fastRamSpan
        return read8Slow(addr);
    }
    void write8(uint32_t addr, uint8_t v) {
        addr = normalizeAddress(addr);
        // (pas de garde overlay : write8 n'en a jamais eu — l'overlay est une
        //  redirection de LECTURE, l'écriture va bien en RAM.)
        // DEBUG (NEOST_WATCH=hex, cf. Machine.cpp) : trace datée des écritures dans
        // [watchBase_, watchBase_+0x300) — l'équivalent du breakpoint tracking
        // Hatari « b ($addr).w ! ($addr).w :trace ». Désarmé : un test de bool.
        if (watchHook && addr - watchBase_ < 0x300u) watchHook(addr, v);
        if (addr - rasterBase_ < rasterSpan_) noteRasterWrite(addr);   // ligne que le Shifter lit en ce moment
        if (addr < cpuFastLimit()) { ram[addr] = v; return; }
        // RAM rapide : le crochet NEOST_WATCH a déjà vu l'octet ci-dessus, à la même
        // adresse normalisée que write8Slow lui aurait donnée.
        if (fastRamSpan(addr, 1)) { ttRam[addr - kTtRamBase] = v; return; }
        write8Slow(addr, v);
    }
    // read16 a son propre chemin rapide plutôt que deux read8 : c'est l'accès le
    // plus fréquent de tous (chaque mot de code lu par le 68000 y passe), et la
    // revalidation du cache MMU n'est ainsi payée qu'une fois au lieu de deux.
    // ⚠ ioAccessWidth_ n'est PAS posé ici : il n'est consulté que par les
    // gestionnaires MMIO et par la zone RAM « void », deux chemins que ce raccourci
    // ne peut pas atteindre par construction.
    // RAM rapide (TT-RAM du TT, RAM rapide du Falcon à 68040 ou DFB1), $01000000+ :
    // vrai si les `n` octets de l'accès qui commence à `addr` tombent tous dans la RAM
    // posée. Raccourci des chemins read8Slow/read16Slow/read32/write8Slow/write16/write32,
    // qui y aboutissent à `ttRam[addr - kTtRamBase]` octet par octet sans autre effet :
    //  · normalizeAddress est l'identité sur cette plage. TT et 68040 : seules les
    //    adresses < $01000000 ou >= $FF000000 sont repliées. DFB1 : taille de 64 ou
    //    128 Mio (Machine::setTtRamSize), donc `off & (size - 1)` = off, et les banques
    //    spéciales (0, 15, 5 sous 64 Mio, 9 sous 128 Mio) sont hors de la plage. Le test
    //    porte sur l'adresse BRUTE : un mot à cheval sur un miroir du DFB1 (0x0EFFFFFF)
    //    garde le chemin complet, qui normalise chaque octet à part ;
    //  · Nova : fenêtres en $00C00000/$00DC0000 (Falcon) et $FEC00000/$FEDC0000 (TT),
    //    disjointes de $01000000 + 1 Gio au plus ;
    //  · carte de chaleur attachée : fastMask_ est nul, le raccourci est FERMÉ et tout
    //    repasse par read8Slow/write8Slow, seuls à la noter (comme cpuFastLimit) ;
    //  · ioAccessWidth_ et heatFirst_ : rendus à l'identique par le chemin complet
    //    (AccessWidth), ou posés carte attachée seulement ; aucun effet net ici.
    // Les écritures 16/32 bits le ferment aussi quand le crochet NEOST_WATCH est armé.
    // Accès à cheval sur la fin de la RAM : chemin complet (octet hors RAM à $FF).
    // wide32() en dernier : sans RAM rapide (ST, STE, Falcon 68030) la taille nulle fait
    // échouer le premier test, sans calculer le modèle à chaque accès.
    bool fastRamSpan(uint32_t addr, unsigned n) const { return fastRamSpanWide(addr, n) && wide32(); }
    // Même test quand l'appelant vient de vérifier wide32() (Bus::write16/write32).
    bool fastRamSpanWide(uint32_t addr, unsigned n) const {
        const uint32_t size = uint32_t(ttRam.size()) & fastMask_;
        const uint32_t off = addr - kTtRamBase;
        return off < size && n <= size - off;
    }
    // Accès directs à la RAM rapide, pour un appelant qui vient d'obtenir fastRamSpan(addr, n)
    // vrai (NeostMoira::fastRamCpu) : ce que read8/read16/read32/write8/write16/write32
    // feraient sur cette plage, sans refaire leurs tests (ST-RAM, fenêtre ROM). Les
    // écritures n'y passent que crochet NEOST_WATCH désarmé (cf. fastRamWritable).
    uint8_t fastRamRead8(uint32_t addr) const { return ttRam[addr - kTtRamBase]; }
    uint16_t fastRamRead16(uint32_t addr) const {
        const uint8_t* p = &ttRam[addr - kTtRamBase];
        return uint16_t((p[0] << 8) | p[1]);
    }
    uint32_t fastRamRead32(uint32_t addr) const {
        const uint8_t* p = &ttRam[addr - kTtRamBase];
        return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
    }
    bool fastRamWritable() const { return !watchHook; }
    void fastRamWrite8(uint32_t addr, uint8_t v) { ttRam[addr - kTtRamBase] = v; }
    void fastRamWrite16(uint32_t addr, uint16_t v) {
        uint8_t* p = &ttRam[addr - kTtRamBase];
        p[0] = uint8_t(v >> 8); p[1] = uint8_t(v);
    }
    void fastRamWrite32(uint32_t addr, uint32_t v) {
        uint8_t* p = &ttRam[addr - kTtRamBase];
        p[0] = uint8_t(v >> 24); p[1] = uint8_t(v >> 16); p[2] = uint8_t(v >> 8); p[3] = uint8_t(v);
    }
    bool read16FastRam(uint32_t addr, uint16_t& word) {
        const uint32_t limit = cpuFastLimit();
        if (addr < 8 || addr >= limit || addr + 1 >= limit) return false;
        word = uint16_t((ram[addr] << 8) | ram[addr + 1]);
        return true;
    }

    uint16_t read16(uint32_t address) {
        const uint32_t addr = normalizeAddress(address);
        uint16_t word;
        if (read16FastRam(addr, word)) return word;
        const uint32_t off = addr - romBase;             // cf. read8 : non signé
        // ⚠ `off + 1` seul déborderait à 0 quand off == 0xFFFFFFFF (addr == romBase-1,
        // p.ex. $DFFFFF sous un TOS 256 Ko) → `0 < rom.size()` vrai → rom[0xFFFFFFFF]
        // (lecture hôte hors bornes). Le premier test `off < rom.size()` coupe ce cas
        // AVANT l'addition ; le second gère le mot à cheval sur la fin de ROM.
        if (off < romFastSize() && off + 1 < romFastSize())
            return uint16_t((rom[off] << 8) | rom[off + 1]);
        if (fastRamSpan(address, 2)) {                   // adresse brute : cf. fastRamSpan
            const uint8_t* p = &ttRam[address - kTtRamBase];
            return uint16_t((p[0] << 8) | p[1]);
        }
        return read16Slow(address);
    }
    uint32_t read32(uint32_t addr);
    void     write16(uint32_t addr, uint16_t v);
    void     write32(uint32_t addr, uint32_t v);

    // Cycle RAM du MCU (vidéo, son DMA STE) : adresse 22 bits posée sur le bus RAM,
    // décodée par le seul MMU — ni ROM, ni cartouche, ni MMIO, ni rabattement des
    // vecteurs $0-$7 sur la ROM (réservé aux lectures CPU).
    // [B] ST-4081 feuilles 23 à 25 (ST4081S.PDF, sha256 935c4dd9), « Memory addr mux », table de la feuille 23 :
    //     ADDRSELB = 1 pose l'adresse vidéo, son ou de rafraîchissement, 0 celle du DMA ou du CPU.
    // ⚠ Ces cycles n'enregistrent RIEN dans la carte de chaleur et gardent
    // mmuFastLimit(), jamais fermé : la vidéo y passe à chaque mot affiché et
    // n'est pas enregistrée. Le son DMA et les DMA disque se notent chez leur
    // appelant (DmaSound::fifoRefill, dmaRead8/dmaWrite8).
    uint8_t ramCycleRead8(uint32_t addr) {
        addr &= ramCycleMask();
        if (addr < mmuFastLimit()) return ram[addr];
        return ramSpaceRead8(addr);
    }
    uint16_t ramCycleRead16(uint32_t addr) {
        addr &= ramCycleMask();
        if (addr + 1 < mmuFastLimit()) return uint16_t((ram[addr] << 8) | ram[addr + 1]);
        return ramCycleRead16Slow(addr);
    }

    // Écriture d'un cycle RAM (DMA disque/ACSI) : même décodage que ramCycleRead8 —
    // MMU seul, banque vide = écriture perdue, $0-$7 compris (la GLUE ne protège les
    // vecteurs qu'en lecture CPU, cf. dmaWrite8).
    void ramCycleWrite8(uint32_t addr, uint8_t v) {
        addr &= ramCycleMask();
        if (addr < mmuFastLimit()) { ram[addr] = v; return; }
        const int64_t phys = mmuTranslate(addr);
        if (phys >= 0) ram[static_cast<std::size_t>(phys)] = v;
    }

    // Accès mémoire des contrôleurs DMA (FDC, ACSI ; le son STE passe par ramCycleRead8).
    // [B] ST-4081 feuille 2 (ST4081S.PDF, sha256 935c4dd9), porte P2008 : IXDMAB actif suffit à
    //     sélectionner la RAM — TOUT cycle DMA la vise ; ROM (P2021) et RVEC (P2015)
    //     l'exigent inactif, donc ni ROM, ni cartouche, ni vecteurs $0-$7 servis
    //     par la ROM, ni MMIO. L'adresse posée est le compteur DMA (`ADDR = dma_reg`,
    //     :134). Il a 24 bits sur STE (feuille 16) ; au-delà de 4 Mo, RAMSEL reste bas (feuille 19, PJ002) et le
    //     cycle est perdu. [D] Hatari stMemory.c:748,762 @ f0736b24 (STMemory_DMA_ReadByte/
    //     WriteByte) lit le plan CPU (ROM lisible, écriture en $0-$7 perdue) : écart voulu,
    //     RTL d'abord.
    // Jamais de bus error : une banque vide relit le bus ouvert ([F], cf. ramSpaceRead8),
    // une écriture y est perdue. Ni wait state ni test superviseur (propres au CPU).
    uint8_t  dmaRead8 (uint32_t addr);
    void     dmaWrite8(uint32_t addr, uint8_t v);

    // Lecture SANS effet de bord pour le débogueur/désassembleur (équivalent du
    // get_iword_debug d'Hatari) : RAM/ROM/cartouche lues telles quelles, MMIO et
    // trous → 0xFF SANS dispatcher vers les puces (une lecture $FFFC02 ou $FF8604
    // depuis le débogueur ne doit ni consommer l'état ACIA/FDC ni facturer de
    // wait states — cf. Cpu68k::read16Dasm).
    uint8_t  peek8 (uint32_t addr) const;
    uint16_t peek16(uint32_t addr) const { return uint16_t((peek8(addr) << 8) | peek8(addr + 1)); }
    // Lecture sans effet de bord pour l'explorateur de bitmaps : la RAM telle que la
    // voient la vidéo et les DMA (MMU seul, PAS de ROM en $0-$7), puis ROM et
    // cartouche comme peek8. Renvoie false sur un trou (banque vide, MMIO, espace non
    // décodé) : l'explorateur l'affiche alors comme tel au lieu d'un faux $FF.
    bool peekMapped8(uint32_t addr, uint8_t& v) const;
    // Écriture de l'éditeur de dessin (gui/PaintEditor), pendant de peekMapped8 limité à
    // la RAM : ST-RAM telle que la MMU la décode, puis TT-RAM ou RAM rapide. Jamais la
    // ROM, la cartouche, un registre, la mémoire d'une carte graphique ni un trou : renvoie
    // false et ne touche à rien. Aucun effet de bord (ni carte de chaleur, ni attente) ;
    // les caches se vident à part, une fois par lot (core/PaintModel, BusPaintMemory).
    bool pokeRam8(uint32_t addr, uint8_t v);
    bool ramAt(uint32_t addr) const;          // pokeRam8 y écrirait

    // Recopie des vecteurs reset SSP/PC ($0-$7) depuis la ROM en RAM — port de
    // STMemory_SetDefaultConfig ([D] stMemory.c:230 @ f0736b24) : sur le vrai ST le GLUE mappe
    // ces 8 octets sur la ROM en permanence ; sans cette copie, l'idiome de
    // reboot à chaud « move.l $4.w,a0 ; jmp (a0) » lirait 0. À appeler à chaque
    // reset machine et après chargement d'une ROM.
    void     seedResetVectors();

    // Fenêtre d'adresses décodée vers la ROM TOS (port memory.c map_banks ROMmem) :
    // une ROM à $E00000 répond sur TOUT $E00000-$EFFFFF (1 Mo, 16 banques), pas
    // seulement sur la taille du fichier — au-delà du TOS chargé on lit 0 (tampon
    // Hatari à zéro), jamais de bus error en LECTURE ; les ÉCRITURES fautent sur
    // toute la fenêtre. Une ROM historique à $FC0000 occupe 3 banques (192 Ko =
    // exactement le fichier).
    // STE : le GST MCU (netlist Atari du 4081, archive de C. Zietz) ne décode que
    // /ROM2-/ROM1-/ROM0 = $E00000-$EBFFFF (768 Ko) ; $EC0000-$EFFFFF n'a pas de
    // DTACK → bus error. Écart assumé avec Hatari (1 Mo), aligné sur le matériel —
    // cf. docs/HATARI_DIVERGENCES.md. Mega STE inchangé (pas de netlist).
    uint32_t romWindowSize() const {
        // [B] Atari TT030 Hardware Reference Manual §V : $E00000–$EFFFFF
        // décodés, même si les puces physiques ne fournissent que 512 Kio.
        if (machine == MachineType::Tt) return 0x100000u;
        if (romBase != stmap::ROM_E00000) return 0x30000u;
        return machine == MachineType::Ste ? 0xC0000u : 0x100000u;
    }

    // STE : sélections ROM du GST MCU décodées (DTACK) sans puce derrière, hors
    // fenêtre TOS — /ROM6 $D00000-$D3FFFF, /ROM5 $D40000-$D7FFFF et /ROMP
    // $FE0000-$FE1FFF. Source : netlist Atari du 4081 (archive ASIC de C. Zietz,
    // 4081P2, porte AF8 « ROMXB » = DTACK ROM : IROM0-4, /ROM5, /ROM6, /ROMP) ; le
    // « irom6 | irom6 » de gstmcu.v (MiSTer) est une coquille. En LECTURE, pas de
    // bus error : bus ouvert. Les écritures fautent toujours (lecture seule).
    // Bit « gamecart » posé ($FF9000) : /ROM4 et /ROM3 passent en $D80000-$DBFFFF
    // et $DC0000-$DFFFFF (cf. steCartRelocated).
    bool steRomSelectVoid(uint32_t addr) const {
        return machine == MachineType::Ste &&
               ((addr >= 0xD00000u && addr < 0xD80000u) ||
                (addr >= 0xFE0000u && addr < 0xFE2000u));
    }
    // Registre « gamecart » du GST MCU ($FF9000, bit 0 de l'octet pair ; netlist
    // 4081P10 : bascule GAMECART, D = ID8, effacée au reset RESB/PORB). À 1, le
    // port cartouche quitte $FA0000-$FBFFFF (bus error) pour $D80000-$DFFFFF
    // (cf. cartPortSelect).
    bool gameCart = false;
    // La cartouche SYSTÈME du HD GEMDOS (invention de NeoST, absente d'un vrai STE)
    // ne déménage pas : son trap #1 vit en $FA002A et doit rester joignable.
    // TT : le même registre. [B] Atari, « Design Specification for TT MCU » (techpubs, PGSTREAM/TEXT/MCU.TXT, sha256
    //     40d321e2…), « Cartridge port control register » : D8 à 1, /ROM4 en $D80000 et /ROM3 en $DC0000, 0 au reset ;
    //     « implemented in the MCU to match the spec from the STE ». D9 y vaut 0, comme sur STE.
    bool hasGameCart() const { return machine == MachineType::Ste || machine == MachineType::Tt; }
    bool steCartRelocated() const { return hasGameCart() && gameCart && !gemdos; }
    bool steCartWindow(uint32_t addr) const {
        return steCartRelocated() && addr >= 0xD80000u && addr < 0xE00000u;
    }
    // Port cartouche sélectionné par `addr` (normalisée) : vrai si le décodeur
    // abaisse /ROM4 ou /ROM3, et `port` reçoit l'adresse telle que la cartouche la
    // voit — $FA0000 ou $FB0000 selon la sélection, plus A1-A15 (le port n'a pas
    // d'autres lignes d'adresse). Seul décodage du port pour read8Slow, peek8,
    // peekMapped8, busFault et heatLocate.
    // [B] Schéma Atari ST4081S (archive ASIC de C. Zietz, ASICs-new.zip sha256
    //     89512ee7…, 4081_COMBO/4081/DWG/pdf/ST4081S.PDF, page 2) : IROM4BA = NA5
    //     P2022 (XAXXXX, FXXXXX, GCB, ROM, IAS) et IROM3BA = NA5 P2031 (FXXXXX,
    //     XBXXXX, GCB…) sont gardés par GCB, GAMECART inversé (I1 P2017) ; IROM4BB
    //     (P2029 : DXXXXX, MIXED28, GAMECART…) et IROM3BB (P2036 : MIXED2C) les
    //     remplacent. Bit posé, $FA0000-$FBFFFF n'abaisse ni /ROM4 ni /ROM3 : la
    //     cartouche n'y voit aucun cycle, rien n'y rend DTACK (porte AF8 P2057),
    //     d'où la bus error du compteur BERR. ROM n'est vrai qu'en lecture (NA3
    //     P2021 sur IRWZ) : une écriture faute dans les deux fenêtres.
    bool cartPortSelect(uint32_t addr, uint32_t& port) const {
        if (steCartRelocated()) {
            if (addr < 0xD80000u || addr >= 0xE00000u) return false;
            port = stmap::CART_BASE | (addr >= 0xDC0000u ? 0x10000u : 0u) | (addr & 0xFFFFu);
            return true;
        }
        if (addr < stmap::CART_BASE || addr >= stmap::CART_END) return false;
        port = addr;
        return true;
    }

    // Vrai si un accès OCTET à `addr` provoque une bus error sur le 68000 (aucun
    // circuit ne décode l'octet). Modèle porté de Hatari (ioMem.c + memory.c) :
    // tout l'espace $FF8000-$FFFFFF est bus error PAR DÉFAUT, puis on « whiteliste »
    // les registres réellement câblés selon le modèle (cf. ioFault_). Hors IO, les
    // trous $400000-$F9FFFF et $FF0000-$FF7FFF fautent aussi. Le matériel optionnel
    // (blitter, son DMA) est détecté par EmuTOS via ces bus errors.
    bool busFault(uint32_t addr) const;

    // Bus error pour un accès CPU de `n` octets (1/2/4) à partir de `addr`.
    // Trois étages, portés de Hatari :
    //  1. Écritures TOUJOURS fautives (ROMmem_put / SysMem_put) : ROM TOS, port
    //     cartouche, et les 8 premiers octets de RAM (miroir ROM des vecteurs reset).
    //  2. Mode UTILISATEUR (bit S du SR = 0) : $0-$7FF (variables système) et tout
    //     l'espace IO $FF8000-$FFFFFF sont réservés au superviseur (SysMem_get/put +
    //     is_super_access d'ioMem.c) — c'est la « protection mémoire » du GLUE/MMU.
    //     Seul le CPU est concerné : blitter/DMA passent par read8/write8 sans ce test
    //     (équivalent BusMode != BUS_MODE_CPU d'Hatari).
    //  3. Carte par octet (whitelist) : un accès word/long ne FAUTE que si TOUS ses
    //     octets tombent en zone bus error. Ainsi `move.w $FF8204` fonctionne (octet
    //     pair fautif + octet impair valide) alors que `move.b $FF8204` faute.
    //  CHEMIN CHAUD : le CPU appelle busFaultN à CHAQUE accès (~5,5 % des
    //  instructions au profil callgrind, presque entièrement pour rien). La RAM
    //  ordinaire — au-dessus des variables système, sous les 4 Mo — ne faute JAMAIS,
    //  ni en lecture ni en écriture, ni en mode utilisateur : aucun des trois étages
    //  ci-dessous ne la concerne (étage 1 = ROM/cartouche/$0-$7, étage 2 = $0-$7FF et
    //  espace IO, étage 3 = busFault(), dont la toute première ligne renvoie false
    //  pour tout `addr < $400000`). On court-circuite donc l'appel hors ligne.
    bool busFaultN(uint32_t addr, unsigned n, bool write) const {
        if (machineHas68030(machine)) {
            // 68030 (TT, Falcon) : même raccourci, déduit de busFaultNSlow pour un accès
            // dont le premier ET le dernier octet tombent dans la ST-RAM peuplée au-dessus
            // de $800 (ni écriture interdite, ni protection superviseur, ni trou), en
            // TT-RAM, ou, en lecture, dans la fenêtre ROM. Adresses brutes < $01000000 :
            // normalizeAddress y est l'identité sur les deux machines. Le reste — $0-$7FF,
            // espace d'E/S, image $FFxxxxxx du TT, débordements — prend le chemin complet.
            // Gain mesuré : docs/PERFORMANCE.md § 7.
            // RAM rapide d'abord, sans calculer la fin de la ST-RAM : une adresse >= $01000000
            // ne peut pas satisfaire le test de la ST-RAM (fenêtre <= $F00000), ni une
            // adresse plus basse celui de la RAM rapide. Même verdict, dans le même ordre.
            const uint32_t last = addr + n - 1;
            if (last >= addr) {
                if (addr >= kTtRamBase) {
                    if (wide32() && last - kTtRamBase < ttRam.size()) return false;
                } else {
                    const uint32_t stEnd = std::min<uint32_t>(uint32_t(ram.size()), stRamWindowEnd());
                    if (addr >= stmap::VECTORS_END && last < stEnd) return false;
                }
                if (!write && addr >= romBase && last < romBase + romWindowSize()) return false;
            }
            return busFaultNSlow(addr, n, write);
        }
        addr &= stmap::ADDR_MASK;
        if (addr >= stmap::VECTORS_END && addr < 0x400000) return false;
        // LECTURE en ROM TOS : jamais fautive sur toute la fenêtre décodée (étage 3
        // → busFault). L'ÉCRITURE, elle, faute toujours (étage 1) → chemin complet.
        if (!write && addr >= romBase && addr < romBase + romWindowSize()) return false;
        return busFaultNSlow(addr, n, write);
    }
    bool busFaultNSlow(uint32_t addr, unsigned n, bool write) const;
    bool protectedBusCycle(uint32_t addr, bool write) const;
    // Falcon : adresse sans réponse que seul le chien de garde du COMBEL termine (cf. raiseBusError).
    bool falconSlowBerr(uint32_t addr) const {
        addr &= stmap::ADDR_MASK;
        return !(falconBusControl_ & 0x20) || (addr >= 0xFF8600u && addr < 0xFF8610u) ||
               (addr >= 0xFF8900u && addr < 0xFF8926u) || (addr >= 0xFF8A00u && addr < 0xFF8A40u);
    }
    // Durée du chien de garde en horloges de 8 MHz, avant doublement par le bit 7 (cf. raiseBusError).
    int falconBerrBusClocks() const { return (falconBusControl_ & 0x80) ? 256 : 128; }
    // Falcon en mode de bus STE : écriture en mode utilisateur sous $800, acquittée sans toucher la RAM.
    // [A] czietz, Atari-Forum p484168. [D] Même effet dans la netlist, sans RAS ni CAS (docs/COMBEL_NETLIST.md @ v0.1).
    bool falconSilentWrite(uint32_t addr) const;
    // Dernière faute sur un registre IO ABSENT du modèle courant (étage 4 : la carte
    // ioMem, pas la protection superviseur ni une écriture interdite), et leur compte.
    // Pour un frontend qui veut dire QUEL matériel manquait : le CPU ne garde que sa
    // dernière faute, qu'un double défaut écrase par l'erreur d'adresse sur la pile
    // (cas Stardust sous TOS 1.04). Diagnostic, hors de l'état.
    uint32_t lastMissingIoFault() const { return lastMissingIo_; }
    uint32_t lastMissingIoPc() const { return lastMissingIoPc_; }          // instruction fautive
    uint32_t lastMissingIoVector() const { return lastMissingIoVector_; }  // vecteur 2 à cet instant
    uint64_t missingIoFaults() const { return missingIoCount_; }
    // Dernière écriture du CPU perdue dans l'espace RAM hors des banques peuplées (au-delà
    // de la RAM de la machine, sous 4 Mo) par une instruction EN RAM, avec l'instruction,
    // et leur compte. Un programme qui en fait réclame souvent plus de mémoire (New Zealand
    // Story de D-Bug, docs/CASE_STUDIES.md) ; celles du TOS (sondage des banques au boot,
    // bombes) partent de la ROM et ne comptent pas. Diagnostic pour la mémoire automatique
    // du cœur libretro, hors de l'état.
    uint32_t lastVoidWrite() const { return lastVoidWrite_; }
    uint32_t lastVoidWritePc() const { return lastVoidWritePc_; }
    uint64_t voidWrites() const { return voidWriteCount_; }

    // Auto-test DÉTERMINISTE du modèle de bus error (whitelist par octet) : vérifie
    // que RAM/ROM/cartouche ne fautent pas, que $FF0000-$FF7FFF et les trous fautent,
    // et l'INVARIANT clé (un word ne faute que si TOUS ses octets fautent) sur une
    // frontière trouvée dynamiquement dans l'espace IO. Force le superviseur (la branche
    // user-mode ferait tout fauter). Renvoie true si OK ; détaille sur stderr. Appelé par
    // neost-headless --bus-selftest.
    bool busSelfTest();

    // Largeur de l'accès MMIO en cours (1/2/4 octets). Les registres FDC $FF8604/06
    // ne tolèrent que les mots (Hatari nIoMemAccessSize) ; read16/write16 posent 2.
    uint8_t ioAccessWidth() const { return ioAccessWidth_; }

    // Composants branchés sur le bus (injectés par main.cpp, pas de propriété).
    // Broche /RESET du 68000 (instruction RESET, $4E70) : réinitialise les PÉRIPHÉRIQUES
    // sans toucher au CPU ni à l'ordonnanceur — port de customreset() d'Hatari
    // (cpu/hatari-glue.c:54). Un loader de jeu/démo s'en sert pour faire taire la machine
    // héritée du TOS ; sans elle, le YM continuait de jouer, les timers MFP du TOS
    // tiraient des IRQ dans le code du jeu, et le moteur disquette restait en rotation.
    void peripheralReset();

    Shifter* shifter = nullptr;
    YM2149*  psg     = nullptr;
    MmuGlue* glue    = nullptr;
    Mfp* mfpTt = nullptr;
    Mfp*     mfp     = nullptr;   // contrôleur d'interruptions 68901
    Ikbd*    ikbd    = nullptr;   // ACIA clavier
    Fdc*     fdc     = nullptr;   // contrôleur disquette + DMA
    DmaSound* dmasnd = nullptr;   // son DMA STE ($FF8900) — optionnel
    Blitter* blitter = nullptr;   // blitter ($FF8A00) — Mega ST / STE / Mega STE
    // Fenêtre PRE_START du blitter non-hog (cycles bus ABSOLUS, -1 = inactive) :
    // un accès bus CPU daté dans [start, end) est signalé au blitter, qui le compte
    // à tort comme sien — bug « 63 accès » (cf. Blitter::notePreStartCpuAccess).
    // Champs ICI pour que le test du chemin chaud CPU soit un simple load (Cpu68k.cpp).
    int64_t blitterWinStart = -1;
    int64_t blitterWinEnd   = -1;
    bool    blitterMasterAccess = false;   // accès en cours fait par le blitter, jamais à cheval sur un état
    // Fenêtre CPU du blitter non-hog (port BLITTER_PHASE_COUNT_CPU_BUS, modèle CE
    // d'Hatari) : true = le blitter attend que le CPU consomme ses 64 accès bus ;
    // chaque accès CPU est signalé (Blitter::noteCpuBusAccess), le 64ᵉ relance le
    // blitter. Champ ICI pour la même raison que blitterWinStart/End.
    bool    blitterCountCpu = false;
    Rtc*     rtc     = nullptr;   // horloge RP5C15 ($FFFC21) — Mega ST / Mega STE
    MidiAcia* midi   = nullptr;   // ACIA MIDI ($FFFC04) — bouclage OUT→IN
    Cpu68k*  cpu     = nullptr;   // pour rafraîchir l'IPL après un accès MMIO
    // Vol de cycles bus par un maître DMA (blitter, DMA disquette…) — A23 : la
    // primitive UNIQUE. Elle stalle le CPU (addBusWaitCycles) et, HORS quantum
    // seulement (callback d'échéance, discriminé par Cpu68k::inRun), crédite
    // l'ordonnanceur (addStolenCycles) — dans le quantum, `ran` capte déjà l'avance
    // et créditer la compterait deux fois. Ce couple invariant vivait recopié dans
    // Blitter::billCycles ET Fdc::billDmaCycles (« MÊME INVARIANT QUE BL3 ») ; le
    // troisième maître de bus l'aurait recopié une troisième fois.
    void stealBusCycles(Scheduler* sched, int n);
    // Watch d'écriture (debug, cf. write8) : hook posé par Machine si NEOST_WATCH.
    // Adresses de la ligne vidéo en cours de lecture (ST, Mega ST, STE, Mega STE), tenues par le
    // Shifter : une écriture qui y tombe lui est montrée AVANT de modifier la RAM (Shifter::noteRamWrite).
    // Envergure nulle : aucune ligne suivie. Reposées à chaque trame et à chaque ligne, hors état sauvegardé.
    void setRasterWindow(uint32_t base, uint32_t span) { rasterBase_ = base; rasterSpan_ = span; }
    uint32_t rasterBase_ = 0, rasterSpan_ = 0;
    void noteRasterWrite(uint32_t addr);
    uint32_t watchBase_ = 0xFF000000u;
    std::function<void(uint32_t, uint8_t)> watchHook;

    // ---- Carte de chaleur (core/HeatMap.hpp) — outil d'observation, hors état ----
    // Attacher ferme les chemins rapides inline (cpuFastLimit, romFastSize) : tout
    // accès CPU, blitter ou hôte tombe alors dans read8Slow/write8Slow, qui sont
    // strictement équivalents pour la RAM et la ROM et seuls à tester `heat_`.
    // nullptr détache et rouvre les raccourcis. Machine::attachHeatMap branche aussi
    // le CPU (exécution, fautes) et l'horloge.
    void setHeatSink(HeatMap* h);
    HeatMap* heatSink() const { return heat_; }
    // Limites courantes des raccourcis, pour les tests : celle des chemins CPU
    // inline (0 carte attachée) et celle des cycles RAM vidéo/DMA (jamais fermée).
    uint32_t cpuFastLimitNow() const { return cpuFastLimit(); }
    uint32_t mmuFastLimitNow() const { return mmuFastLimit(); }
    // Accès vu par le CPU (ou par le blitter, ou par l'hôte — cf. heatHostActor),
    // adresse logique telle que read8/write8 la reçoivent. `count` : cf. HeatMap::note.
    void heatNoteAccess(uint32_t addr, unsigned n, bool write, bool count);
    // Instruction retirée de `len` octets à `pc` (Cpu68k, à la retraite).
    void heatNoteExec(uint32_t pc, uint32_t len);
    // Cycle RAM d'un maître DMA (adresse posée sur le bus RAM, MMU seul).
    void heatNoteRamCycle(uint32_t addr, unsigned n, bool write, HeatMap::Source src, bool count);
    // Transfert par pointeur hôte (hostRamPtr) : plage RAM contiguë.
    void heatNoteHostRange(uint32_t addr, uint32_t len, bool write, HeatMap::Source src);
    // Posé autour des accès bus faits PAR L'HÔTE pendant une instruction (pilote
    // GEMDOS servi dans le gestionnaire de l'opcode magique) : ils sortent en
    // Master/hôte et non en lecture/écriture du CPU. Sans effet sur l'émulation.
    bool heatHostActor = false;
    struct HeatHostScope {
        Bus& bus; bool saved;
        explicit HeatHostScope(Bus& b) : bus(b), saved(b.heatHostActor) { b.heatHostActor = true; }
        ~HeatHostScope() { bus.heatHostActor = saved; }
    };
    // Suspend l'enregistrement le temps d'une relecture interne qui n'est pas un
    // cycle bus (remplissage de ligne du cache Mega STE). Les raccourcis restent
    // fermés : la relecture prend le même chemin, seule la note est omise.
    struct HeatPause {
        Bus& bus; HeatMap* saved;
        explicit HeatPause(Bus& b) : bus(b), saved(b.heat_) { b.heat_ = nullptr; }
        ~HeatPause() { bus.heat_ = saved; }
    };
    // Émulation disque dur GEMDOS (redirection des appels GEMDOS vers un dossier
    // hôte, port de Hatari gemdos.c). Non nul = HD GEMDOS actif : le CPU intercepte
    // alors les opcodes magiques de la cartouche système (cf. Cpu68k::run). Posé par
    // le frontend via GemdosHd::setDirectory. Cf. io/GemdosHd.hpp.
    GemdosHd* gemdos = nullptr;
    // Contrôleur série SCC Z85C30 ($FF8C80-$FF8C87) — Mega STE, TT et Falcon (cf.
    // machineHasScc). IRQ niveau 5 vectorisée, filtrée par le SCU sur Mega STE et TT.
    // Posé par Machine. Cf. io/Scc.hpp.
    Scc*     scc    = nullptr;
    // DSP56001 du Falcon : port hôte $FFA200-$FFA207. Posé par Machine sur Falcon
    // seulement. `dspSync` amène le DSP à l'instant de l'accès (Machine::syncDsp) ;
    // `dspHostChanged` est appelé après chaque accès hôte (HREQ, tranches du
    // Scheduler). Cf. io/Dsp56001.hpp.
    Dsp56001* dsp = nullptr;
    // Crossbar, DMA son et codec du Falcon ($FF8900-$FF8943, GPIO comprise). Posé par
    // Machine sur Falcon seulement. Cf. core/Crossbar.hpp.
    Crossbar* crossbar = nullptr;
    std::function<void()> dspSync;
    std::function<void()> dspHostChanged;
    // Port IDE du Falcon ($F00000-$F0003F), hors de l'espace MMIO. Nul : la plage
    // fait une bus error, comme avant l'existence du contrôleur (lot D).
    FalconIdePort* falconIde = nullptr;
    bool falconIdeSelect(uint32_t addr) const {
        return falconIde && machine == MachineType::Falcon && addr >= 0xF00000u && addr <= 0xF0003Fu;
    }
    // Moniteur branché sur le Falcon : champ M1:M0 de $FF8006. [B] Falcon030 Toolkit
    // Developer Documentation v1.1 (1993-02-01), Hardware.14-15, et DevDoc 1992-10-01
    // PDF p. 26 (Hardware.15) : 00 ST mono, 01 ST couleur, 10 VGA, 11 TV ; broches 18-19
    // du port vidéo « internally pulled high ». Position en bits 7-6 de $FF8006 :
    // [D] Hatari stMemory.c:405-409 @ a03cd7c3.
    enum class FalconMonitor : uint8_t { Mono = 0, Rgb = 1, Vga = 2, Tv = 3 };
    FalconMonitor falconMonitor = FalconMonitor::Vga;
    FalconMonitor falconMonitorType() const;
    // Carte réseau NE2000 sur le port cartouche (EtherNEC — extension NeoST).
    // Non nul + activée = les lectures dans $FA0000-$FBFFFF sont décodées comme
    // accès EtherNEC AVANT la ROM cartouche. Posé par Machine. Cf. io/Ne2000.hpp.
    Ne2000*  ne2000 = nullptr;
    // Contrôleur hôte USB ISP1160 du NetUSBee (extension NeoST) : fenêtres
    // $FA0000/$FA8000/$FB8000/$FBC000 décodées AVANT la NE2000 — qui peut voir le
    // même accès (latch LSB = LECTURE du CR, cf. io/Isp1160.hpp). Posé par Machine.
    Isp1160* isp1160 = nullptr;
    // Périphériques du port cartouche abonnés aux signaux /ROM3, /ROM4, /UDS
    // (clés de protection…) : consultés dans l'ordre, avant la ROM cartouche et le
    // GEMDOS HD. Cf. core/CartDevice.hpp. Posés par Machine (addCartDevice).
    std::vector<CartDevice*> cartDevices;
    bool udsObserved = false;   // au moins un abonné veut /UDS (évite la boucle par cycle)
    void addCartDevice(CartDevice* d) { removeCartDevice(d); cartDevices.push_back(d); refreshUds(); }
    void removeCartDevice(CartDevice* d) {
        cartDevices.erase(std::remove(cartDevices.begin(), cartDevices.end(), d), cartDevices.end());
        refreshUds();
    }
    void refreshUds() {
        udsObserved = false;
        for (const CartDevice* d : cartDevices) udsObserved = udsObserved || d->wantsUds();
    }
    void udsCycle(uint32_t addr) { for (CartDevice* d : cartDevices) d->udsCycle(addr); }

    // Profil machine : décide quel matériel optionnel répond (son DMA STE, etc.)
    // et où une bus error se produit. Posé par Machine. Défaut : 1040 STE.
    MachineType machine = MachineType::Ste;

    // Dernier mot vu sur le bus de DONNÉES par le CPU (≈ regs.db du cœur UAE,
    // mis à jour par les overrides mémoire de NeostMoira : mot = valeur, octet =
    // valeur dupliquée sur les deux voies). Une lecture dans la zone RAM « void »
    // (banque absente / au-delà de la config MMU, < $400000) relit ce mot au lieu
    // de 0 : rien ne pilote le bus, il garde sa dernière valeur (cf. Hatari
    // VoidMem_bget/wget → regs.db).
    uint16_t cpuDb = 0;
    // [B] tIn/Newline, Anatomy of a Compofylla (2024-07-11), « Like clockwork » :
    // en RAM absente le Shifter ingère les mots CPU successifs, un mot / 4 cycles.
    // https://beyondbrown.mooo.com/post/anatomy/ ; cadence relatée, phase à confirmer.
    // Historique borné : couvre plusieurs lignes, consommé au commit HBL.
    // [F] Seuls les mots CPU sont suivis ici ; autres maîtres du bus à modéliser.
    static constexpr uint32_t kVideoBusHistory = 1024;
    std::array<int64_t, kVideoBusHistory> videoBusClock{};
    std::array<uint16_t, kVideoBusHistory> videoBusWord{};
    uint32_t videoBusNext = 0, videoBusCount = 0;
    void latchCpuDb(uint16_t value, int64_t clock) {
        cpuDb = value;
        if (videoBusCount && clock < videoBusClock[(videoBusNext - 1) % kVideoBusHistory]) {
            videoBusNext = videoBusCount = 0; // remise à zéro de l'horloge CPU
            videoBusClock.fill(0); videoBusWord.fill(0);
        }
        videoBusClock[videoBusNext] = clock;
        videoBusWord[videoBusNext] = value;
        videoBusNext = (videoBusNext + 1) % kVideoBusHistory;
        if (videoBusCount < kVideoBusHistory) ++videoBusCount;
    }
    uint16_t videoRead16At(uint32_t addr, int64_t clock);


    // Données brutes exposées au débogueur (visualiseur hexa ImGui). Pas de
    // getters : l'accès direct est l'objet même de la "boîte à hack".
    std::vector<uint8_t> ram;
    std::vector<uint8_t> ttRam;
    std::vector<uint8_t> rom;
    std::vector<uint8_t> cart;        // ROM cartouche ($FA0000) — vide si absente
    uint32_t romBase = stmap::ROM_E00000;

    // Version du TOS chargé (mot big-endian de l'en-tête ROM, offset 2 ; 0x0104,
    // 0x0206…). Lue par loadTos, consultée par l'émulation GEMDOS HD (certains
    // comportements diffèrent selon la version, cf. GemdosHd).
    uint16_t tosVersion = 0;

    // Pointeur DIRECT dans ram[] pour un accès hôte contigu de `len` octets à partir
    // de l'adresse ST `addr` (traduction MMU incluse). Renvoie nullptr si la plage
    // n'est pas entièrement en RAM peuplée et contiguë. Utilisé par l'émulation
    // GEMDOS HD pour copier des données fichier en bloc (port de
    // STMemory_STAddrToPointer + STMemory_CheckAreaType). NE PAS utiliser pour la
    // MMIO ni au-delà de la RAM.
    uint8_t* hostRamPtr(uint32_t addr, uint32_t len);

    // Ancien overlay de boot ($0-$7 servis par la ROM le temps de lire SSP/PC au
    // reset). Le décodage le rend désormais inutile : la GLUE sert la ROM à TOUTE
    // lecture CPU de $0-$7, pas seulement au reset (cf. read8Slow). Gardé parce
    // qu'il est sérialisé (format d'état) et posé par Cpu68k::reset ; il n'est plus
    // consulté par le décodage.
    bool bootOverlay = true;

    // Registre Cache/CPU MegaSTE $FF8E21 (octet) : bit0 = cache 16 Ko (0=off),
    // bit1 = vitesse CPU (0=8 MHz, 1=16 MHz).
    // [B] Atari, brouillon du manuel de service Mega STE, fichier du 21 févr. 1992
    // (Techpubs, MEGASERV.TXT) § 2.2.6.4 : « Bit 0 enables the cache and bit 1 selects
    // the processor speed ». Latché et relisible (cf. Hatari
    // IoMemTabMegaSTE_CacheCpuCtrl_WriteByte). L'écriture applique l'EFFET réel :
    // bascule du débit cycles via Cpu68k::setMegaSteSpeed + invalidation du cache
    // si bit0 retombe. Reset = 0 (8 MHz, sans cache) — cf. megaSteReset().
    uint8_t megaSteCacheCtrl = 0;

    // ---- Cache externe 16 Ko du Mega STE (port Hatari m68000.c MegaSTE_Cache_*) --
    // 8192 lignes × 1 mot (2 puces TAG RAM 35 ns + 2 RAM 85 ns sans wait state).
    // Adresse 24 bits → tag = bits 14-23, ligne = bits 1-13, bit 0 ignoré (mots).
    // Ici : les DONNÉES seulement (tags + valeurs) ; la facturation des cycles
    // (hit = 4 cycles CPU 16 MHz, miss = accès cadencé bus 8 MHz) est faite par le
    // cœur Moira dans Cpu68k.cpp. Cachable : RAM ST (< 4 Mo) toujours, ROM TOS en
    // lecture ; JAMAIS l'IO ni la cartouche. Invalidé par : bit0 de $FF8E21 → 0,
    // reset, bus error, et usage de BGACK (blitter / DMA disque) — cf. les appels
    // à megaSteCacheFlushIfEnabled().
    struct MegaSteCache {
        uint8_t  valid[8192];
        uint16_t tag[8192];
        uint16_t value[8192];
    };
    MegaSteCache megaSteCache = {};
    bool megaSteCacheEnabled() const { return (megaSteCacheCtrl & 0x01) != 0; }
    void megaSteCacheFlush();
    void megaSteCacheFlushIfEnabled() { if (megaSteCacheEnabled()) megaSteCacheFlush(); }
    // `super` = bit S du SR au moment de l'accès (un accès user < $800 fauterait,
    // donc n'est jamais caché — cf. MegaSTE_Cache_Addr_Cacheable).
    bool megaSteCacheable(uint32_t addr, int size, bool write, bool super) const;
    bool megaSteCacheRead(uint32_t addr, int size, uint16_t& val, bool super);
    bool megaSteCacheUpdate(uint32_t addr, int size, uint16_t val, bool write, bool super);
    // Reset matériel du couple cache/vitesse (MegaSTE_CPU_Cache_Reset) : $FF8E21=0.
    // L'appelant repasse aussi le CPU à 8 MHz (Cpu68k::setMegaSteSpeed(false)).
    void megaSteReset() { megaSteCacheCtrl = 0; megaSteCacheFlush(); }

    // Coprocesseur MC68881 OPTIONNEL du Mega STE, mappé $FFFA40-$FFFA5F (cf.
    // Fpu.hpp — émulation fonctionnelle). Défaut : absent → bus error, la
    // sonde TOS/diagnostic conclut « FPU not found » comme Hatari. Passer par
    // setFpuPresent (et non fpu.present directement) : la carte des bus errors
    // ($FFFA40 whitelisté ou non) doit être reconstruite.
    Fpu fpu;
    void setFpuPresent(bool present) { fpu.present = present; ioFaultBuilt_ = false; }

    // SCU MegaSTE ($FF8E01-$FF8E0F) : gate d'interruptions (cf. Scu.hpp), TOUJOURS actif
    // sur MegaSTE (comme `SCU_IsEnabled` d'Hatari). La livraison d'IPL le consulte dans
    // Cpu68k::neostUpdateIpl.
    Scu scu;

    // Joypads / paddles / lightpen STE et Mega STE ($FF9200-$FF9222). Cf. StePads.hpp
    // pour le multiplexage et les DIP switches Mega STE.
    StePads stePads;
    // Branchement hôte des ports DB15 (configuration, HORS save-state). Par défaut
    // rien n'y est branché : un STE sans joypad lit ses lignes au repos, et un seul
    // joystick hôte ne doit pas piloter à la fois le DB9 (IKBD) et le DB15 — un jeu
    // qui lit les deux verrait chaque geste deux fois. [D] Hatari joy.c @ v2.6.0 :
    // JOYID_JOYPADA/B ont leur propre réglage, JOYSTICK_DISABLED par défaut.
    // Activé (--ste-pads, ste_pads=1) : les pads recopient les joysticks ST.
    bool stePadsWired = false;
    void setStePadInput(uint8_t joy0, uint8_t joy1) {
        if (stePadsWired) stePads.setJoystick(joy0, joy1);
        else              stePads.setJoystick(0, 0);
    }
    void setStePadAnalog(int pad, float x, float y) {
        if (stePadsWired) stePads.setAnalog(pad, x, y);
    }
    // Boutons d'une manette complète (Jagpad : B, C, Option, Pause, pavé 12 touches ;
    // masque StePads::JAG_*) tenus sur les pads A (port 1) et B (port 0). ENTRÉE posée
    // par le frontend avant chaque trame, comme setStePadInput, et HORS save-state : le
    // bloc StePads garde son format, et l'entrée de la trame suivante la repose.
    void setStePadButtons(uint32_t padA, uint32_t padB) {
        stePadButtons_[0] = stePadsWired ? padA : 0;
        stePadButtons_[1] = stePadsWired ? padB : 0;
    }
    uint32_t stePadButtons_[2] = {0, 0};

private:
    Nova nova_;
    uint32_t novaMemoryBase() const { return machine == MachineType::Tt ? 0xFEC00000u : 0x00C00000u; }
    uint32_t novaIoBase() const { return machine == MachineType::Tt ? 0xFEDC0000u : 0x00DC0000u; }
    uint32_t novaIoOffset(uint32_t addr) const { return addr - novaIoBase(); }
    bool novaMemorySelect(uint32_t addr) const {
        return novaEnabled() && addr - novaMemoryBase() < Nova::kVramSize;
    }
    bool novaIoSelect(uint32_t addr) const {
        // [C, contrat du pilote] EmuTOS init_nova/detect_mach lit le port
        // $6EEC sans handler d'erreur, même si seul l'ET4000 est présent.
        return novaEnabled() && novaIoOffset(addr) < 0x10000;
    }
    uint8_t  read8Slow (uint32_t addr);          // décodage complet (cf. read8)
    uint8_t  ramSpaceRead8(uint32_t addr);       // $0-$3FFFFF par le MMU, banque vide = bus ouvert
    uint16_t ramCycleRead16Slow(uint32_t addr);  // cf. ramCycleRead16
    uint16_t read16Slow(uint32_t addr);
    void     write8Slow(uint32_t addr, uint8_t v);

    uint8_t  mmioRead8 (uint32_t addr);
    void     mmioWrite8(uint32_t addr, uint8_t v);

    // =========================================================================
    //  A31 — TABLE DE PLAGES MMIO (2026-08-28)
    //
    //  Avant : deux chaînes de `if` de ~110 lignes chacune (mmioRead8 /
    //  mmioWrite8), à ORDRE SÉMANTIQUE IMPLICITE. Ajouter une puce demandait de
    //  toucher les deux, au bon endroit, sans que rien ne dise où était « le bon
    //  endroit ». La table le dit : une ligne par puce, plage INCLUSIVE, porte
    //  explicite, et les deux dispatches se réduisent à une recherche.
    //
    //  ⚠ Ce que la table N'A PAS absorbé, et pourquoi : le port cartouche
    //  ($FA0000-$FBFFFF, read8Slow/write8Slow). L'ISP1160 et la NE2000 y voient
    //  TOUS DEUX le même accès — ce n'est pas un « premier qui répond gagne »,
    //  c'est un bus partagé sans schéma connu. Le forcer dans une table de
    //  premier-match serait le décrire faux.
    // =========================================================================
    // Masque des profils (un bit par MachineType) sur lesquels une ligne PEUT répondre.
    // Deux lignes ne se recouvrent que si leurs masques sont disjoints : le Falcon
    // remplace des puces du STE aux mêmes adresses (VIDEL, Crossbar), et l'ordre des
    // lignes ne doit pas plus trancher pour lui que pour les autres.
    static constexpr uint8_t mbit(MachineType t) { return uint8_t(1u << unsigned(t)); }
    static constexpr uint8_t kAllMachines = 0x3F;
    struct MmioSlot {
        uint32_t lo, hi;                          // plage INCLUSIVE
        uint8_t  machines;                        // profils possibles (cf. mbit) ; claims affine
        // Porte : puce câblée + modèle de machine + parité d'adresse quand elle
        // compte (le RTC ne décode que les adresses IMPAIRES). Rendre false =
        // l'accès retombe sur la GLUE, exactement comme avant.
        bool    (Bus::*claims)(uint32_t) const;
        uint8_t (Bus::*read)(uint32_t);
        void    (Bus::*write)(uint32_t, uint8_t);
        const char* name;
    };
    static const MmioSlot* mmioTable(std::size_t& count);
    const MmioSlot* mmioSlotFor(uint32_t addr) const;
    // Index de mmioSlotFor sur $FF8000-$FFFFFF : rang de la ligne de la table dont la
    // plage couvre l'adresse pour le modèle courant (0xFF : aucune), rebâti quand le
    // modèle change. Cache hors état : même résultat que le parcours de la table, dont
    // les plages sont disjointes par profil (mmioTableDisjoint). Le port hôte du DSP,
    // dernière ligne, était cherché à chaque lecture du 68030 qui l'interroge.
    static constexpr uint32_t kMmioIndexBase = 0xFF8000u;
    mutable std::vector<uint8_t> mmioIndex_;
    mutable uint8_t mmioIndexMachines_ = 0;

    // Portes (cf. MmioSlot::claims).
    bool claimsShifter (uint32_t) const { return shifter != nullptr; }
    bool claimsPsg     (uint32_t) const { return psg != nullptr; }
    bool claimsFdc     (uint32_t) const { return fdc != nullptr; }
    bool claimsDmaSnd  (uint32_t) const { return dmasnd && machineHasDmaSound(machine); }
    bool claimsBlitter (uint32_t) const { return blitter && machineHasBlitter(machine); }
    bool claimsMfp     (uint32_t) const { return mfp != nullptr; }
    bool claimsMfpTt   (uint32_t) const { return mfpTt != nullptr; }
    bool claimsIkbd    (uint32_t) const { return ikbd != nullptr; }
    bool claimsMidi    (uint32_t) const { return midi != nullptr; }
    // RTC RP5C15 : registres sur adresses IMPAIRES uniquement — une adresse paire
    // de la plage n'appartient PAS au RTC et doit retomber sur la glue.
    bool claimsRtc     (uint32_t a) const { return (a & 1) && rtc && machineIsMega(machine); }
    bool claimsStePads (uint32_t) const { return machineIsSte(machine) || machine == MachineType::Falcon; }
    bool claimsMsteCtrl(uint32_t) const { return machine == MachineType::MegaSte; }
    bool claimsFpu     (uint32_t) const { return (machine == MachineType::MegaSte || machine == MachineType::MegaSt) && fpu.present; }
    bool claimsScu     (uint32_t) const { return machine == MachineType::MegaSte || machine == MachineType::Tt; }
    bool claimsScc     (uint32_t) const { return machineHasScc(machine) && scc; }
    // Falcon030 : registres décodés par le COMBEL et le VIDEL hors des puces ST.
    bool claimsFalcon  (uint32_t) const { return machine == MachineType::Falcon; }
    bool claimsFalconNvram(uint32_t a) const { return machine == MachineType::Falcon && (a == 0xFF8961u || a == 0xFF8963u); }
    bool claimsDsp     (uint32_t) const { return dsp && machineHasDsp(machine); }
    bool claimsCrossbar(uint32_t a) const;

    // Handlers : les CORPS des anciennes branches, déplacés tels quels.
    // $FF8007, contrôle du bus. [B] Falcon030 DevDoc 1992-10-01, Hardware.10 (PDF p. 21,
    // lu sur l'image) et Toolkit v1.1 (1993-02-01) Hardware.10 : « CPUCLK Set to 8MHz at
    // reset, then set to 16MHz by TOS » → bit 0 à 0 au reset. [D] Hatari
    // src/ioMemTabFalcon.c:139-154 @ a03cd7c3 : bit 5 = 1 bus Falcon, bit 6 = démarrage à
    // chaud. Tout à 0 à la mise sous tension (sources : Bus::resetFalconIo).
    uint8_t falconBusControl_ = 0;
    TtRtc ttRtc_;
    FalconNvram falconNvram_;
    Videl videl_;
    void syncTtPaletteToSt(unsigned index);
    std::array<uint8_t, 512> ttPalette_{};
    std::array<uint8_t, 2> ttVideoMode_{};
    bool ttHdFloppy_ = true; // Caractéristique de la machine, conservée au reset.
    bool dfbRegister(uint32_t addr) const { return falconDfb1() && (addr & ~15u) == 0x00F1DFB0; }
    uint8_t dfbReadRegister(uint32_t addr) const;
    uint8_t dfbControl_ = 0xFD, dfbSpiControl_ = 3;
    int64_t dfbSpiDone_ = 0; // échéance sur le bus de 8 MHz
    FalconCpu falconCpu_ = FalconCpu::Mc68030; // Configuration du processeur et de sa carte.
    uint8_t readTtSccDma(uint32_t addr);
    void writeTtSccDma(uint32_t addr, uint8_t value);
    void syncTtSccDmaIrq();
    void resetTtSccDma();
    uint32_t ttSccDmaAddress_ = 0, ttSccDmaCount_ = 0;
    uint8_t ttSccDmaControl_ = 0, ttSccDmaLanes_ = 0;
    std::array<uint8_t, 4> ttSccDmaResidue_{};
    uint8_t rdShifter(uint32_t a);  void wrShifter(uint32_t a, uint8_t v);
    uint8_t rdPsg    (uint32_t a);  void wrPsg    (uint32_t a, uint8_t v);
    uint8_t rdFdc    (uint32_t a);  void wrFdc    (uint32_t a, uint8_t v);
    uint8_t rdDmaSnd (uint32_t a);  void wrDmaSnd (uint32_t a, uint8_t v);
    uint8_t rdBlitter(uint32_t a);  void wrBlitter(uint32_t a, uint8_t v);
    uint8_t rdMfp    (uint32_t a);  void wrMfp    (uint32_t a, uint8_t v);
    uint8_t rdIkbd   (uint32_t a);  void wrIkbd   (uint32_t a, uint8_t v);
    uint8_t rdMidi   (uint32_t a);  void wrMidi   (uint32_t a, uint8_t v);
    bool aciaOddByteIsChipCycle(uint32_t a) const;   // STE : octet impair = cycle ACIA (cf. Bus.cpp)
    void vpaCycleWait(uint32_t addr);                // $FFFC08-$FFFDFF et horloge des Mega : cycle /VPA
    uint8_t rdRtc    (uint32_t a);  void wrRtc    (uint32_t a, uint8_t v);
    uint8_t rdStePads(uint32_t a);  void wrStePads(uint32_t a, uint8_t v);
    uint8_t rdMsteCtl(uint32_t a);  void wrMsteCtl(uint32_t a, uint8_t v);
    uint8_t rdFpu    (uint32_t a);  void wrFpu    (uint32_t a, uint8_t v);
    uint8_t rdScu    (uint32_t a);  void wrScu    (uint32_t a, uint8_t v);
    uint8_t rdScc    (uint32_t a);  void wrScc    (uint32_t a, uint8_t v);
    uint8_t rdFalconCfg(uint32_t a);    void wrFalconCfg(uint32_t a, uint8_t v);
    uint8_t rdCrossbar(uint32_t a);     void wrCrossbar(uint32_t a, uint8_t v);
    uint8_t rdFalconNvram(uint32_t a);  void wrFalconNvram(uint32_t a, uint8_t v);
    uint8_t rdVidel(uint32_t a);        void wrVidel(uint32_t a, uint8_t v);
    uint8_t rdDsp    (uint32_t a);  void wrDsp    (uint32_t a, uint8_t v);

public:
    // Contrôle de COHÉRENCE de la table, appelable sans machine (cf.
    // tests/selftest_logic.cpp). Deux plages qui se recouvrent rendraient l'ordre
    // des lignes significatif — c'est-à-dire le défaut qu'A31 corrige. Renvoie
    // false et NOMME les deux coupables.
    static bool mmioTableDisjoint(const char** a, const char** b);
    // Nombre de plages décrites — pour qu'un test puisse dire « la table n'est pas
    // vide » plutôt que de valider le vide.
    static std::size_t mmioTableSize();
    // Plages et noms de la table, pour l'affichage (régions nommées de la carte de
    // chaleur, core/HeatMapView) : rien d'autre que ce que la table déclare.
    struct MmioRange { uint32_t lo, hi; const char* name; };
    static std::vector<MmioRange> mmioRanges();
    // Blocs que mmioRead8/mmioWrite8 décodent HORS de la table pour la machine
    // courante : palette et mode vidéo TT, SCSI et son DMA, DMA SCC, RTC, DIP du
    // Falcon, et le registre « gamecart » du
    // STE ($FF9000). Vide sur ST, Mega ST et
    // Mega STE. Pour l'affichage seulement (carte de
    // chaleur) ; tenue à jour avec le décodage qu'elle décrit (Bus.cpp, juste avant
    // mmioRead8). `name` court, `longName` pour l'interface.
    struct IoBlock { uint32_t lo, hi; const char* name; const char* longName; };
    std::vector<IoBlock> machineIoBlocks() const;
    // Nom de la puce qui répond à `addr` sur CETTE machine (porte claims comprise),
    // nullptr si l'accès retomberait sur la GLUE. Aucun accès, aucun effet.
    const char* mmioChipAt(uint32_t addr) const {
        const MmioSlot* s = mmioSlotFor(addr);
        return s ? s->name : nullptr;
    }
private:

    // Décodage de banques MMU ($FF8001) : adresse logique RAM (<4Mo) → index
    // physique dans ram[], ou -1 si la banque visée n'est pas peuplée (void).
    // Port fidèle de Hatari stMemory.c (RAS/CAS + aliasing). Cf. Bus.cpp.
    int64_t  mmuTranslate(uint32_t addr) const;

    // -------------------------------------------------------------------------
    //  Cache de décodage MMU — le gain le plus gros du chemin chaud.
    //
    //  mmuTranslate() refaisait le décodage COMPLET de $FF8001 à chaque octet :
    //  lecture de la config, deux `switch` de taille de banque, une division pour
    //  la taille de RAM posée, puis le remappage RAS/CAS. Le profil callgrind d'un
    //  boot TOS le mesurait à ~7 % des instructions du programme, pour 12,8 millions
    //  d'appels en 300 trames — alors que le résultat ne dépend QUE de deux
    //  entrées : l'octet de config et la taille de ram[].
    //
    //  On mémorise donc le décodage et on le REVALIDE par comparaison de ces deux
    //  entrées, plutôt que par une invalidation explicite posée aux sites d'écriture :
    //  impossible d'en oublier un (écriture $FF8001, changement de taille RAM,
    //  reset, chargement de save-state…), au prix de deux comparaisons.
    //
    //  mmuFastLimit_ = longueur du préfixe [0, limite) sur lequel la traduction est
    //  l'IDENTITÉ. C'est le cas dès qu'une banque est annoncée à sa taille réelle
    //  (ce que fait tout TOS après son sizing mémoire) : les remappages RAS/CAS se
    //  réduisent alors à `addr & (taille-1)` recollé au début de banque, soit `addr`.
    //  Config exotique (banque sur-déclarée pour un test de RAM, banque vide) →
    //  limite 0 ou réduite à la banque 0, et le décodage complet reprend la main.
    // -------------------------------------------------------------------------
    mutable uint32_t    mmuFastLimit_ = 0;
    mutable uint8_t     mmuCacheConf_ = 0xFF;               // 0xFF = jamais bâti
    mutable std::size_t mmuCacheRam_  = static_cast<std::size_t>(-1);
    // rebuildMmuCache dépend AUSSI de `machine` (règle banque 1 : ST/Mega ST lisent
    // les bits 0-1 de $FF8001, STE/Mega STE calquent la banque 1 sur la banque 0,
    // cf. Bus.cpp:245). `machine` doit donc faire partie de la clé de revalidation,
    // sinon une bascule ST↔STE à chaud (Machine::reconfigure, Machine.hpp:136) qui
    // ne change ni conf ni taille RAM laisserait le cache rance. (Aucune config
    // atteignable ne produit d'octet faux aujourd'hui — les limites ST/STE coïncident
    // sur les tailles standard — mais on ne laisse pas le piège armé.)
    mutable MachineType mmuCacheMachine_ = MachineType::Ste;
    void rebuildMmuCache(uint8_t conf) const;

    // Config mémoire effective. Sans Glue branchée (tests unitaires du Bus seul),
    // on la dérive de la RAM posée — exactement ce que faisait mmuTranslate.
    uint8_t mmuConfNow() const {
        return glue ? glue->memConfig_ : memConfigForBytes(ram.size());
    }
    uint32_t mmuFastLimit() const {
        if (machineHas68030(machine)) return static_cast<uint32_t>(ram.size());
        const uint8_t conf = mmuConfNow();
        if (conf != mmuCacheConf_ || ram.size() != mmuCacheRam_ || machine != mmuCacheMachine_)
            rebuildMmuCache(conf);
        return mmuFastLimit_;
    }

    // Raccourcis des SEULS chemins inline du CPU (read8/read16/write8). mmuFastLimit()
    // garde son sens — la vidéo et les DMA (ramCycle*, videoRead16At) le lisent et ne
    // doivent pas être ralentis par la carte de chaleur —, d'où ce membre dédié :
    // cpuFastLimit_ = mmuFastLimit_, ou 0 carte attachée, recalculé par
    // rebuildMmuCache et setHeatSink. Même revalidation, même coût qu'avant : la
    // fermeture ne coûte AUCUN test. 68030 et fenêtre ROM : un ET avec fastMask_
    // (tous bits à 1, ou 0 carte attachée), pas de branchement.
    // Toujours en ligne : le profil du TT (sample, 2026-12-04) le montrait appelé hors ligne
    // depuis write8/read16 — 2 à 4 % du temps d'un 68030 pour un ET (docs/PERFORMANCE.md § 7).
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((always_inline))
#endif
    uint32_t cpuFastLimit() const {
        if (machineHas68030(machine)) return static_cast<uint32_t>(ram.size()) & fastMask_;
        const uint8_t conf = mmuConfNow();
        if (conf != mmuCacheConf_ || ram.size() != mmuCacheRam_ || machine != mmuCacheMachine_)
            rebuildMmuCache(conf);
        return cpuFastLimit_;
    }
    std::size_t romFastSize() const { return rom.size() & fastMask_; }
    mutable uint32_t cpuFastLimit_ = 0;
    uint32_t fastMask_ = 0xFFFFFFFFu;
    HeatMap* heat_ = nullptr;
    // Premier octet de l'accès mot/long le plus extérieur en cours (posé par
    // read16Slow, read32, write16, write32, carte attachée seulement). Un octet compte
    // sa cellule s'il l'ouvre (adresse paire), s'il est seul (accès octet) ou s'il est
    // le premier de l'accès : un mot ou un long DÉSALIGNÉ du 68030 compte aussi la
    // cellule de son premier octet impair, qu'il datait sans la compter.
    uint32_t heatFirst_ = 0;
    bool heatCounts(uint32_t addr) const {
        return ioAccessWidth_ == 1 || !(addr & HeatMap::kCellMask) || addr == heatFirst_;
    }
    // Région et décalage physiques d'une adresse CPU (cf. HeatMap) ; false hors
    // de toute région (trou, banque vide).
    bool heatLocate(uint32_t addr, bool write, HeatMap::Region& r, uint32_t& off) const;

    // Carte de bus error de l'espace IO ($FF8000-$FFFFFF), 1 octet par adresse
    // (1 = bus error, 0 = registre câblé ou « void »). Construite à la demande
    // depuis les tables Hatari (ioMemTabST/STE) selon `machine`. Cf. buildIoFault.
    mutable uint32_t             lastMissingIo_  = 0;   // cf. lastMissingIoFault
    mutable uint32_t             lastMissingIoPc_ = 0, lastMissingIoVector_ = 0;
    uint32_t                     lastVoidWrite_ = 0, lastVoidWritePc_ = 0;
    uint64_t                     voidWriteCount_ = 0;
    mutable uint64_t             missingIoCount_ = 0;
    mutable std::vector<uint8_t> ioFault_;
    mutable MachineType          ioFaultMachine_ = MachineType::St;
    mutable bool                 ioFaultBuilt_   = false;
    void buildIoFault() const;       // (re)construit ioFault_ pour `machine`

    mutable uint8_t ioAccessWidth_ = 1;   // largeur accès CPU courant (cf. ioAccessWidth)

    std::string cartPath_;           // chemin de l'image cartouche montée
};
