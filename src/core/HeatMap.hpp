// =============================================================================
//  HeatMap.hpp — Carte de chaleur des accès mémoire (lot 1 : l'enregistreur).
//
//  Qui touche quelle cellule de la mémoire, comment, et quand. Quatre types
//  d'accès : lecture et écriture de DONNÉES par le CPU, exécution d'instruction
//  par le CPU, et accès d'un autre MAÎTRE du bus (blitter, DMA disque, son DMA,
//  transfert hôte par pointeur). Les prélectures d'instruction ne sont PAS des
//  lectures : le code exécuté se voit en Exec, jamais en Read.
//
//  ⚠ OUTIL D'OBSERVATION, PAS ÉTAT MACHINE. La carte n'entre dans aucune
//  sérialisation, n'appelle aucune fonction de l'émulation (ni sync, ni wait
//  state, ni lecture à effet de bord) : attachée ou non, la machine suit la même
//  trajectoire à l'octet près. Détachée, elle ne coûte rien — le Bus ferme alors
//  ses chemins rapides seulement quand une carte est attachée (cf. Bus::setHeatSink).
//
//  Indexation PHYSIQUE : une cellule de ST-RAM est un index dans Bus::ram (un
//  miroir MMU allume donc la même cellule), la TT-RAM un décalage depuis
//  Bus::kTtRamBase, la ROM un décalage depuis romBase, la cartouche depuis
//  $FA0000 et les E/S depuis $FF8000.
//
//  Horloge : celle du faisceau (Scheduler::liveNow, cycles du bus à 8 MHz, la
//  même sur un Mega STE à 16 MHz). Unité ≈ une ligne (cycles >> 9), +1 pour que
//  0 signifie « jamais ». Pas de décroissance : l'intensité se calcule à
//  l'affichage depuis l'âge. Reset, reconfiguration et TOUT chargement d'état
//  (retour arrière compris, plus tôt ou plus tard) effacent la carte
//  (Cpu68k::heatNewEpoch) ; une horloge qui recule l'efface aussi (syncClock).
//
//  Granularité : la cellule est le MOT de 16 bits (kCellShift = 1). L'API prend
//  des adresses d'octet et une longueur ; passer à l'octet ne change que
//  kCellShift (et les tests qui comptent des cellules).
//
//  Aucune dépendance GUI. (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

class Scheduler;

class HeatMap {
public:
    // Type d'accès. Indice des tableaux par type ci-dessous.
    enum Kind : uint8_t { Read = 0, Write = 1, Exec = 2, Master = 3 };
    static constexpr int kKinds = 4;

    // Espaces physiques indexés (cf. en-tête).
    enum class Region : uint8_t { StRam = 0, TtRam, Rom, Cart, Io, Ide };
    static constexpr int kRegions = 6;

    // Source d'un accès Master (couche détail).
    enum class Source : uint8_t { None = 0, Blitter = 1, Disk = 2, Sound = 3, Host = 4 };

    // ---- Géométrie --------------------------------------------------------------
    static constexpr unsigned kCellShift = 1;                       // 1 = mot, 0 = octet
    static constexpr uint32_t kCellMask  = (1u << kCellShift) - 1u; // octets d'une cellule - 1
    static constexpr unsigned kPageShift = 12;                      // 4 Ko d'adresses par page
    static constexpr uint32_t kPageBytes = 1u << kPageShift;
    static constexpr uint32_t kCellsPerPage = kPageBytes >> kCellShift;
    static constexpr unsigned kClockShift = 9;                      // 512 cycles ≈ une ligne

    // Couche détail (allouée seulement si setDetail(true)) : compte saturant par
    // type, PC (début d'instruction) du dernier lecteur et du dernier écrivain
    // CPU, source du dernier accès Master.
    struct Detail {
        uint32_t count[kKinds][kCellsPerPage];
        uint32_t readPc[kCellsPerPage];
        uint32_t writePc[kCellsPerPage];
        uint8_t  masterSrc[kCellsPerPage];
    };
    // Une page : la date de chaque cellule par type (0 = jamais) et la date la
    // plus récente de la page par type — le rendu saute les pages froides sans
    // lire leurs cellules.
    struct Page {
        uint32_t last[kKinds];
        uint32_t stamp[kKinds][kCellsPerPage];
        std::unique_ptr<Detail> detail;
    };

    HeatMap();
    ~HeatMap();
    HeatMap(const HeatMap&) = delete;
    HeatMap& operator=(const HeatMap&) = delete;

    // ---- Horloge ----------------------------------------------------------------
    // Sans ordonnanceur (tests sur un Bus seul), l'horloge est celle posée à la main.
    void setScheduler(const Scheduler* s) { sched_ = s; }
    void setManualClock(int64_t cycles) { manualClock_ = cycles; }
    // Lit l'horloge et efface la carte si elle a reculé. Renvoie la date courante.
    uint32_t syncClock();
    // Incrémenté à chaque effacement : un enregistrement différé (instruction en
    // attente de retraite) compare l'époque pour ne pas survivre à un effacement.
    uint64_t epoch() const { return epoch_; }

    // ---- Couche détail ------------------------------------------------------------
    // Activée : les pages déjà allouées reçoivent leur détail au prochain accès.
    // Désactivée : les détails sont libérés.
    void setDetail(bool on);
    bool detail() const { return detail_; }
    // Invalidation des comptes, y compris si le détail est réactivé aussitôt.
    uint64_t countEpoch() const { return countEpoch_; }

    // ---- Enregistrement --------------------------------------------------------------
    // Date toutes les cellules recouvertes par [off, off+len) dans la région.
    // `count` : le compte de la couche détail est incrémenté (un accès large noté
    // octet par octet ne compte qu'une fois par cellule — cf. Bus::read8Slow).
    // `pc` : début de l'instruction CPU (Read/Write). `src` : maître (Master).
    void note(Kind k, Region r, uint32_t off, uint32_t len,
              uint32_t pc = 0, Source src = Source::None, bool count = true);
    // Libère toutes les pages.
    void clear();

    // ---- Copie figée (« Freeze » de la fenêtre du débogueur) ----------------------
    // Vide la carte et prend l'horloge de `src` (date courante, couche détail, époque)
    // sans ses pages. Une copie figée n'a pas d'ordonnanceur : on n'y appelle ni
    // syncClock ni note — elle se lit, c'est tout.
    void freezeClockFrom(const HeatMap& src);
    // Copie les pages [first, end) de la région `r` de `src` (dates, dates de page et
    // couche détail si elle existe), jusqu'à `budget` octets alloués au plus. Renvoie
    // les octets alloués ; une page qui dépasserait le budget n'est pas copiée.
    std::size_t copyPages(const HeatMap& src, Region r, std::size_t first, std::size_t end,
                          std::size_t budget);
    static constexpr std::size_t kPageMemory = sizeof(Page);
    static constexpr std::size_t kDetailMemory = sizeof(Detail);

    // ---- Lecture ----------------------------------------------------------------
    static uint32_t regionLimit(Region r);              // octets indexables
    std::size_t pageSlots(Region r) const { return pages_[int(r)].size(); }
    const Page* page(Region r, std::size_t index) const {
        const auto& v = pages_[int(r)];
        return index < v.size() ? v[index].get() : nullptr;
    }
    std::size_t allocatedPages() const;
    uint32_t stamp(Kind k, Region r, uint32_t off) const;
    uint32_t count(Kind k, Region r, uint32_t off) const;     // 0 sans couche détail
    uint32_t lastPc(Kind k, Region r, uint32_t off) const;    // Read ou Write
    Source   masterSource(Region r, uint32_t off) const;
    uint32_t lastStamp() const { return lastStamp_; }         // date du dernier syncClock

private:
    Page* pageFor(Region r, uint32_t off);              // alloue au premier accès
    const Page* findPage(Region r, uint32_t off) const;

    std::vector<std::unique_ptr<Page>> pages_[kRegions];
    const Scheduler* sched_ = nullptr;
    int64_t  manualClock_ = 0;
    int64_t  lastClock_   = 0;
    uint32_t lastStamp_   = 0;
    uint64_t epoch_       = 0;
    uint64_t countEpoch_  = 0;
    bool     detail_      = false;
};
