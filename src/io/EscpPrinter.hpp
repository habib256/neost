// =============================================================================
//  EscpPrinter.hpp — imprimante matricielle 9 aiguilles ESC/P (Epson FX-80).
//
//  POURQUOI. Le port parallèle de NeoST savait déjà sortir ses octets dans un fichier
//  (Machine::setPrinterFile). Une copie d'écran Alt+Help ou une page de 1st Word y
//  restait une suite de codes ESC illisible. Ce module joue le rôle de l'imprimante :
//  il reçoit les mêmes octets et dépose des points sur une feuille.
//
//  MODÈLE. Les commandes sont celles de la colonne « 9-Pin ESC/P » du manuel de
//  référence d'Epson ; l'FX-80 est l'imprimante que visent les pilotes du ST (FX80.SYS
//  de GDOS, 1st Word Plus, copie d'écran du TOS).
//  [B] Epson, « ESC/P Reference Manual », éd. de décembre 1997 (escp2ref.pdf, 573 p.,
//      SHA-256 f076d01b522d5fb4f7c68493b90d4d26eb4558de855f44ca84ee0ec178db4787,
//      rapatrié par tools/setup_silicon_refs.sh). Les pages citées dans EscpPrinter.cpp
//      sont celles imprimées en pied de page (C-nn).
//  [B] Epson, « FX-80/FX-100 User's Manual, Volume 1 Tutorial », © 1984, P8294017
//      (Epson_FX-80_User_Manual_1984.pdf, SHA-256 31acdd7e…) : le manuel de l'imprimante
//      modélisée. Page du PDF, puis page imprimée (PDF moins 17).
//
//  LA FEUILLE. Une trame de 240 points par pouce en largeur (la densité graphique la
//  plus fine, ESC Z) sur 216 en hauteur (le pas d'avance le plus fin, ESC J), soit une
//  feuille de 8,5 × 11 pouces en 2040 × 2376 cases. Chaque case porte une quantité
//  d'encre de 0 (papier) à 255 ; deux passages au même endroit noircissent davantage.
//
//  CE QUI N'EST PAS L'FX-80.
//  Les caractères : une matrice 5 × 7 générique, par choix, la police d'Epson étant sous
//      droit d'auteur. [B] Les vraies formes sont publiées : « FX-80 User's Manual » (Epson, 1983,
//      P8294014-0), annexe B, p. 243-247 (p. PDF 274-278), 256 codes sur neuf rangées et onze
//      positions en largeur (six colonnes et cinq intermédiaires ; manuel de 1984, p. PDF 66-68).
//  [B] Le diamètre du point, sur une LX-800 : aiguille de 0,29 mm (« LX-800 Technical Manual »,
//      rév. A, § 1.3, p. 1-6, p. PDF 14), soit 2,7 × 2,5 cases, d'où le pâté de 3 × 3. [F] Le même sur
//      une FX-80, et le noircissement d'un double passage. Tranché par : une page imprimée, scannée.
//  [F] Le temps : l'impression est instantanée, BUSY ne dure pas. [B] Une FX-80 imprime
//      160 caractères par seconde (manuel FX-80, p. PDF 19, 2 ; ESC/P 1997, F-90).
//  [B] La qualité courrier (ESC x) d'une LX-800 : deux passages décalés de 1/216 de pouce, chacun
//      portant la moitié d'un dessin de 11 × 18 points (même manuel, p. 2-35, p. PDF 67). Ici, la même
//      matrice frappée deux fois ; [F] son demi-pas horizontal.
//  Non servis : caractères définis par l'utilisateur (ESC &), jeux internationaux (ESC R,
//  consommé et ignoré), tabulations verticales, espacement proportionnel, code-barres.
//
//  LES MODÈLES. L'FX-80 par défaut ; setModel() en choisit un autre (io/EscpModels.hpp).
//  Chaque modèle n'accepte que les commandes de sa colonne du tableau d'Epson ; l'FX-80 y
//  ajoute celles de son propre manuel (1984) et en suit les règles de style.
//  [F] Une commande que le modèle n'a pas : ESC et l'octet de commande sont perdus, les
//      paramètres qui suivent s'impriment comme du texte. Tranché par : la même séquence
//      envoyée à une vraie imprimante.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <vector>

#include "io/EscpModels.hpp"

class EscpPrinter {
public:
    // Trame de la feuille, en cases par pouce.
    static constexpr int kDpiX = 240, kDpiY = 216;
    // Feuille de 8,5 × 11 pouces (papier en continu de 11 pouces, format des pilotes US).
    static constexpr int kPageW = kDpiX * 17 / 2, kPageH = kDpiY * 11;
    // Zone imprimable : 8 pouces (80 colonnes à 10 cpi), centrée sur la feuille.
    static constexpr int kLeftEdge = kDpiX / 4, kPrintW = kDpiX * 8;

    struct Page {
        int width = kPageW, height = kPageH;
        std::vector<uint8_t> ink;          // width × height, 0 = papier, 255 = encre pleine
        // Ruban de couleur (JX-80, EX-800) : bandes frappées sur la case, kYellow… ;
        // vide sur une imprimante à ruban noir.
        std::vector<uint8_t> bands;
        // Couleur d'une case, papier blanc : 0xAARRGGBB.
        uint32_t argb(std::size_t cell) const;
    };
    enum : uint8_t { kYellow = 1, kMagenta = 2, kCyan = 4, kBlack = 8 };
    // Appelé à chaque feuille éjectée (FF, bas de page, eject()). `number` part de 1.
    using PageSink = std::function<void(const Page& page, unsigned number)>;

    EscpPrinter();
    void setPageSink(PageSink sink) { sink_ = std::move(sink); }

    void put(uint8_t byte);                // un octet du port parallèle
    void eject();                          // éjecte la feuille en cours si elle porte de l'encre
    void powerOn();                        // feuille blanche, réglages d'usine, compteurs à zéro

    // Modèle d'imprimante, par sa clé (« fx80 », « lx800 »…). La feuille en cours est
    // éjectée et les réglages reviennent à ceux d'usine ; les compteurs continuent.
    // Faux si la clé est inconnue (rien ne change).
    bool setModel(const char* key);
    const EscpModel& model() const { return *model_; }
    static const EscpModel* findModel(const char* key);

    const Page& page() const { return page_; }
    bool pageDirty() const { return dirty_; }
    unsigned pagesEjected() const { return ejected_; }
    uint64_t bytesReceived() const { return bytes_; }
    // Change à chaque point déposé et à chaque éjection : un afficheur compare la valeur
    // pour savoir s'il doit redessiner la feuille.
    uint64_t revision() const { return revision_; }

    // Position de la tête, en cases de la trame depuis le coin de la zone imprimable (tests).
    double headX() const { return x_; }
    int headY() const { return y_; }

private:
    enum class Wait : uint8_t { None, Esc, Args, Data };

    void initialize();                     // ESC @
    void control(uint8_t c);
    void escape(uint8_t c);
    void finishArgs();
    void printChar(uint8_t c);
    void graphicsColumn(uint8_t top, bool ninth);
    void dot(double x, int y);
    void lineFeed(int units);
    void newPage();
    void carriageReturn();
    double charAdvance() const;
    void beginGraphics(int dpi, unsigned columns, bool ninePin);
    void need(unsigned n) { wait_ = Wait::Args; argNeed_ = n; args_.clear(); }
    void defaultTabs();
    void setTabs();
    void horizontalTab();
    void beginChar() { chars_.push_back({journal_.size(), x_}); }
    void rewindTo(std::size_t mark);       // ôte de la feuille ce qui suit ce point du journal
    void endLine();                        // la ligne est frappée : plus rien à effacer

    const EscpModel* model_ = &kEscpModels[0];
    Page page_;
    PageSink sink_;
    bool dirty_ = false;
    unsigned ejected_ = 0;
    uint64_t bytes_ = 0, revision_ = 0;

    // Tête : x en cases de 1/240 de pouce depuis la marge de la zone imprimable (fraction
    // gardée : 72, 90 et 144 dpi ne tombent pas sur la trame), y en cases de 1/216.
    double x_ = 0;
    int y_ = 0;

    // Réglages (remis par ESC @).
    int lineSpacing_ = 36;                 // 1/6 de pouce
    int pageLength_ = kPageH;
    int leftMargin_ = 0, rightMargin_ = kPrintW;
    bool elite_ = false, condensed_ = false, wide_ = false, wideLine_ = false;
    bool bold_ = false, doubleStrike_ = false, italic_ = false, underline_ = false;
    bool highPrintable_ = false;           // ESC 6 / ESC 7 : $80-$9F et $FF imprimables
    uint8_t script_ = 0;                   // 0 normal, 1 exposant, 2 indice
    int reassign_[4] = {0, 1, 2, 3};       // ESC ? : densité de ESC K, L, Y, Z
    bool nlq_ = false;                     // ESC x
    uint8_t band_ = kBlack;                // ESC r : bandes du ruban frappées
    int extraSpace_ = 0;                   // ESC SP, en cases
    int bottomMargin_ = 0;                 // ESC N, en cases de 1/216
    std::vector<int> tabs_;                // taquets, en cases depuis la marge gauche

    // Tampon de ligne, pour DEL et CAN. Les points vont droit sur la feuille ; ce journal
    // garde l'état antérieur des cases touchées depuis le dernier CR, LF ou FF, et le départ
    // de chaque caractère que DEL peut encore ôter.
    struct Touched { uint32_t cell; uint8_t ink, band; };
    struct CharStart { std::size_t mark; double x; };
    static constexpr std::size_t kJournalMax = 1u << 20;   // au-delà, la ligne est tenue pour frappée
    std::vector<Touched> journal_;
    std::vector<CharStart> chars_;
    bool dirtyBeforeLine_ = false;

    // Décodage.
    Wait wait_ = Wait::None;
    uint8_t command_ = 0;
    unsigned argNeed_ = 0;
    std::vector<uint8_t> args_;
    unsigned dataLeft_ = 0;                // octets d'image encore attendus
    double dataStep_ = 0;                  // avance de la tête par colonne
    bool dataNinePin_ = false, dataSecond_ = false;
    uint8_t dataTop_ = 0;
};
