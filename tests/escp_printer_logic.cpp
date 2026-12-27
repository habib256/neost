// Imprimante ESC/P 9 aiguilles (io/EscpPrinter) : position de la tête, points déposés et
// feuilles éjectées, commande par commande. Les attentes suivent le manuel cité dans
// io/EscpPrinter.hpp ([B] Epson, « ESC/P Reference Manual », colonne « 9-Pin ESC/P »).
#include "io/EscpPrinter.hpp"

#include <cstdio>
#include <initializer_list>
#include <string>
#include <vector>

int testEscpPrinter() {
    int checks = 0, failures = 0;
    auto check = [&](const char* name, long long got, long long want) {
        ++checks;
        if (got == want) return;
        ++failures;
        std::fprintf(stderr, "[escp-printer] FAIL %s: %lld != %lld\n", name, got, want);
    };
    auto send = [](EscpPrinter& p, std::initializer_list<int> bytes) { for (int b : bytes) p.put(uint8_t(b)); };
    auto text = [](EscpPrinter& p, const std::string& s) { for (unsigned char c : s) p.put(c); };
    // Encre de la case (x, y) de la zone imprimable.
    auto ink = [](const EscpPrinter& p, int x, int y) {
        return int(p.page().ink[std::size_t(y) * EscpPrinter::kPageW + std::size_t(EscpPrinter::kLeftEdge + x)]);
    };
    // Encre totale d'un rectangle de la zone imprimable.
    auto area = [&](const EscpPrinter& p, int x0, int y0, int w, int h) {
        long long sum = 0;
        for (int y = y0; y < y0 + h; ++y) for (int x = x0; x < x0 + w; ++x) sum += ink(p, x, y);
        return sum;
    };

    {   // Texte : avance par caractère, CR, LF, feuille marquée.
        EscpPrinter p;
        check("feuille blanche au départ", p.pageDirty(), 0);
        text(p, "AB");
        check("10 cpi : 24 cases par caractère", int(p.headX()), 48);
        check("un caractère marque la feuille", p.pageDirty(), 1);
        check("le A est dans sa cellule", area(p, 0, 0, 24, 21) > 0, 1);
        check("rien après le B", area(p, 48, 0, 200, 27), 0);
        send(p, {0x0D});
        check("CR : retour à la marge", int(p.headX()), 0);
        send(p, {0x0A});
        check("LF : 1/6 de pouce", p.headY(), 36);
        send(p, {0x1B, 'M'}); text(p, "A");
        check("ESC M : 12 cpi, 20 cases", int(p.headX()), 20);
        send(p, {0x1B, 'P', 0x0F}); text(p, "A");
        check("SI : condensé, 14 cases", int(p.headX()), 34);
        send(p, {0x12, 0x0E}); text(p, "A");
        check("SO : largeur double, 48 cases", int(p.headX()), 82);
        send(p, {0x0A, 0x0D}); text(p, "A");
        check("SO ne vaut que pour sa ligne", int(p.headX()), 24);
    }
    {   // Interlignes et avances.
        EscpPrinter p;
        send(p, {0x1B, '0', 0x0A});
        check("ESC 0 : 1/8 de pouce", p.headY(), 27);
        send(p, {0x1B, '1', 0x0A});
        check("ESC 1 : 7/72", p.headY(), 27 + 21);
        send(p, {0x1B, '3', 10, 0x0A});
        check("ESC 3 n : n/216", p.headY(), 58);
        send(p, {0x1B, 'A', 8, 0x0A});
        check("ESC A n : n/72", p.headY(), 82);
        send(p, {0x1B, 'J', 100});
        check("ESC J n : avance de n/216 sans changer l'interligne", p.headY(), 182);
        send(p, {0x0A});
        check("l'interligne de ESC A est resté", p.headY(), 206);
        send(p, {0x1B, 'j', 6});
        check("ESC j n : recul de n/216", p.headY(), 200);
        send(p, {0x1B, '@', 0x0A});
        check("ESC @ : interligne de 1/6 rétabli", p.headY(), 236);
    }
    {   // Image : ESC K (60 dpi), bit 7 = aiguille du haut, quatre cases par colonne.
        EscpPrinter p;
        send(p, {0x1B, 'K', 3, 0, 0x80, 0x00, 0x01});
        check("ESC K : trois colonnes, 12 cases", int(p.headX()), 12);
        check("bit 7 : aiguille du haut", ink(p, 0, 0), 255);
        check("colonne vide", area(p, 3, 0, 3, 24), 0);
        check("bit 0 : huitième aiguille, 7/72 plus bas", ink(p, 8, 21), 255);
        check("rien au-dessus de la huitième aiguille", area(p, 7, 0, 3, 19), 0);
        // Densités de ESC * : 120, 240, 80, 72, 90 et 144 dpi.
        const int dpi[] = {60, 120, 120, 240, 80, 72, 90, 144};
        for (int m = 0; m < 8; ++m) {
            EscpPrinter q;
            if (m == 7) q.setModel("ex800");         // 144 dpi : l'EX-800 seule (T-27)
            send(q, {0x1B, '*', m, 240, 0});
            for (int i = 0; i < 240; ++i) q.put(0xFF);
            char name[64];
            std::snprintf(name, sizeof name, "ESC * %d : 240 colonnes à %d dpi", m, dpi[m]);
            check(name, int(q.headX() + 0.5), 240 * 240 / dpi[m]);
        }
        // Les octets d'image ne sont jamais pris pour des commandes.
        EscpPrinter r;
        send(r, {0x1B, 'L', 4, 0, 0x1B, '@', 0x0C, 0x0A});
        check("image : ESC, @, FF et LF sont des points", r.headY(), 0);
        check("image : quatre colonnes à 120 dpi", int(r.headX()), 8);
        check("image : aucune feuille éjectée", r.pagesEjected(), 0);
        // ESC ^ : deux octets par colonne, neuvième aiguille sur le bit 0 du second.
        EscpPrinter n;
        send(n, {0x1B, '^', 0, 2, 0, 0x00, 0x01, 0x00, 0x00});
        check("ESC ^ : deux colonnes à 60 dpi", int(n.headX()), 8);
        check("ESC ^ : neuvième aiguille", ink(n, 0, 24), 255);
        check("ESC ^ : seconde colonne vide", area(n, 3, 0, 4, 27), 0);
        // ESC ? réassigne la densité de ESC K.
        EscpPrinter a;
        send(a, {0x1B, '?', 'K', 3, 0x1B, 'K', 10, 0});
        for (int i = 0; i < 10; ++i) a.put(0x80);
        check("ESC ? K 3 : ESC K à 240 dpi", int(a.headX()), 10);
    }
    {   // Styles : chacun dépose plus d'encre que le caractère nu, au même endroit.
        auto inked = [&](std::initializer_list<int> before) {
            EscpPrinter p;
            p.setModel("ex800");                     // ESC ! y souligne ; pas sur l'FX-80 (manuel, table 5-1)
            send(p, before);
            text(p, "H");
            return area(p, 0, 0, 60, 30);
        };
        const long long plain = inked({});
        check("gras : plus d'encre", inked({0x1B, 'E'}) > plain, 1);
        check("double frappe : plus d'encre", inked({0x1B, 'G'}) > plain, 1);
        check("souligné : plus d'encre", inked({0x1B, '-', 1}) > plain, 1);
        check("ESC ! $88 : gras et souligné", inked({0x1B, '!', 0x88}) > inked({0x1B, 'E'}), 1);
        check("ESC E puis ESC F : caractère nu", inked({0x1B, 'E', 0x1B, 'F'}), plain);
        check("ESC @ efface les styles", inked({0x1B, 'E', 0x1B, '-', 1, 0x1B, '@'}), plain);
    }
    {   // Positions et marges.
        EscpPrinter p;
        p.setModel("ex800");                         // ESC $ et ESC \ : absents de l'FX-80
        send(p, {0x1B, '$', 30, 0});
        check("ESC $ : n/60 de pouce", int(p.headX()), 120);
        send(p, {0x1B, '\\', 0xF6, 0xFF});
        check("ESC \\ : relatif signé, n/120", int(p.headX()), 100);
        send(p, {0x0D, 0x1B, 'l', 10, 0x0D});
        check("ESC l : marge gauche en colonnes", int(p.headX()), 240);
        send(p, {0x08});
        check("BS ne passe pas la marge gauche", int(p.headX()), 240);
        send(p, {0x1B, '@', 0x1B, 'Q', 4});
        text(p, "ABCDE");
        check("ESC Q : le cinquième caractère passe à la ligne", p.headY(), 36);
        check("… en début de ligne", int(p.headX()), 24);
    }
    {   // Feuilles : FF, bas de page, éjection, numérotation.
        std::vector<unsigned> pages;
        std::vector<long long> inkOf;
        EscpPrinter p;
        p.setPageSink([&](const EscpPrinter::Page& page, unsigned number) {
            pages.push_back(number);
            long long sum = 0;
            for (uint8_t v : page.ink) sum += v;
            inkOf.push_back(sum);
        });
        send(p, {0x0C});
        check("FF sur une feuille blanche : rien n'est éjecté", pages.size(), 0);
        text(p, "page 1");
        send(p, {0x0C});
        check("FF : une feuille", pages.size(), 1);
        check("la feuille éjectée porte de l'encre", inkOf.empty() ? 0 : inkOf[0] > 0, 1);
        check("la suivante est blanche", p.pageDirty(), 0);
        check("la tête remonte en haut", p.headY(), 0);
        text(p, "x");
        for (int i = 0; i < 66; ++i) send(p, {0x0A});
        check("66 lignes : la feuille suivante arrive seule", pages.size(), 2);
        check("numérotation", pages.size() == 2 && pages[0] == 1 && pages[1] == 2, 1);
        text(p, "reste");
        p.eject();
        check("eject : la feuille en cours sort", pages.size(), 3);
        p.eject();
        check("eject sans encre : rien", pages.size(), 3);
        check("compteur de feuilles", p.pagesEjected(), 3);
        // ESC C NUL n : longueur de page en pouces.
        EscpPrinter s;
        unsigned count = 0;
        s.setPageSink([&](const EscpPrinter::Page&, unsigned) { ++count; });
        send(s, {0x1B, 'C', 0, 2});
        text(s, "x");
        for (int i = 0; i < 12; ++i) send(s, {0x0A});
        check("ESC C NUL 2 : page de deux pouces, douze lignes", count, 1);
    }
    {   // Robustesse : commandes inconnues, paramètres extrêmes, octets hauts.
        EscpPrinter p;
        for (int c = 0; c < 256; ++c) send(p, {0x1B, c, 0, 0, 0, 0});
        for (int i = 0; i < 4096; ++i) p.put(uint8_t(i * 37 + (i >> 3)));
        send(p, {0x1B, '*', 9, 0xFF, 0x1F});
        for (int i = 0; i < 0x1FFF; ++i) p.put(0xFF);
        send(p, {0x1B, '@', 0x0D});
        check("flux quelconque : l'imprimante répond encore", int(p.headX()), 0);
        // Marges incohérentes refusées.
        EscpPrinter m;
        send(m, {0x1B, 'l', 200, 0x1B, 'Q', 0, 0x0D});
        text(m, "A");
        check("marges incohérentes ignorées", int(m.headX()), 24);
        // Caractères définis par l'utilisateur : leurs données ne s'impriment pas.
        EscpPrinter u;
        send(u, {0x1B, '&', 0, 'A', 'A'});
        for (int i = 0; i < 12; ++i) u.put(0xFF);
        check("ESC & : données consommées, rien d'imprimé", u.pageDirty(), 0);
        text(u, "A");
        check("ESC & : le texte reprend ensuite", int(u.headX()), 24);
    }
    {   // Modèles : chacun n'accepte que les commandes de sa colonne du tableau d'Epson
        // (« Command Table », « 9-Pin Printers », T-22 à T-37).
        check("sept modèles", kEscpModelCount, 7);
        check("le modèle par défaut est l'FX-80", std::string(EscpPrinter().model().key) == "fx80", 1);
        check("clé inconnue refusée", EscpPrinter().setModel("lq500"), 0);
        struct Has { const char* key; char cmd; bool want; };
        const Has table[] = {
            {"fx80", '!', true}, {"fx80", '#', true}, {"fx80", '%', true}, {"fx80", '&', true},
            {"jx80", '!', false}, {"fx80", '$', false}, {"fx80", 'D', true},  {"fx80", 'j', true},
            {"fx80", 'x', false}, {"fx80", 'r', false}, {"fx80", '3', true},  {"fx80", 'K', true},
            {"rx80", 'D', false}, {"rx80", 'f', true},  {"rx80", 'e', true},  {"rx80", '^', false},
            {"jx80", 'r', true},  {"jx80", 'x', false}, {"lx800", 'x', true}, {"lx800", 'r', false},
            {"lx800", '!', true}, {"lx800", '$', false}, {"lx800", 'H', true}, {"lx800", 'Z', true},
            {"ex800", 'x', true}, {"ex800", 'r', true}, {"ex800", '$', true}, {"ex800", ' ', true},
            {"lx810", 'm', false}, {"ap2000", 'm', true}, {"ap2000", 'j', false},
        };
        for (const Has& h : table) {
            char name[64];
            std::snprintf(name, sizeof name, "%s : ESC %c %s", h.key, h.cmd, h.want ? "présent" : "absent");
            check(name, EscpPrinter::findModel(h.key)->hasEsc(uint8_t(h.cmd)), h.want);
        }
        // Commande absente : ESC et l'octet de commande sont perdus, le paramètre s'imprime.
        EscpPrinter f; f.setModel("jx80");
        send(f, {0x1B, '!', 'A'});
        check("JX-80 : ESC ! ignoré, son paramètre s'imprime", int(f.headX()), 24);
        check("… comme un caractère", f.pageDirty(), 1);
        EscpPrinter e; e.setModel("ex800");
        send(e, {0x1B, '!', 0x01}); text(e, "A");
        check("EX-800 : ESC ! 1 passe à 12 cpi", int(e.headX()), 20);
        // Densité 7 (144 dpi) : l'EX-800 seule ; ailleurs les colonnes sont consommées.
        EscpPrinter d7;
        send(d7, {0x1B, '*', 7, 2, 0, 0xFF, 0xFF});
        check("FX-80 : ESC * 7 consommé sans rien imprimer", d7.pageDirty(), 0);
        check("… sans déplacer la tête", int(d7.headX()), 0);
        // Changer de modèle éjecte la feuille en cours ; les compteurs continuent.
        unsigned ejected = 0;
        EscpPrinter c;
        c.setPageSink([&](const EscpPrinter::Page&, unsigned n) { ejected = n; });
        text(c, "A");
        check("changement de modèle accepté", c.setModel("jx80"), 1);
        check("… la feuille en cours est éjectée", ejected, 1);
        check("… la nouvelle est blanche", c.pageDirty(), 0);
        text(c, "A"); c.eject();
        check("… la numérotation continue", ejected, 2);
    }
    {   // Règles du manuel FX-80 de 1984 (pages citées dans io/EscpPrinter.cpp).
        auto inked = [&](const char* model, std::initializer_list<int> before) {
            EscpPrinter p; p.setModel(model);
            send(p, before);
            text(p, "H");
            return area(p, 0, 0, 60, 34);
        };
        EscpPrinter p;
        send(p, {0x1B, '!', 'A'}); text(p, "A");
        check("FX-80 : ESC ! A = élite, 12 cpi (table 5-1)", int(p.headX()), 20);
        check("FX-80 : ESC ! @ = pica simple, sans italique", inked("fx80", {0x1B, '!', '@'}), inked("fx80", {}));
        check("FX-80 : ESC ! H = gras", inked("fx80", {0x1B, '!', 'H'}), inked("fx80", {0x1B, 'E'}));
        send(p, {0x0D, 0x1B, '!', 0, 0x1B, '%', 0, 0}); text(p, "A");
        check("FX-80 : ESC % prend deux paramètres", int(p.headX()), 24);
        EscpPrinter e; e.setModel("ex800");
        send(e, {0x1B, '%', 0}); text(e, "A");
        check("EX-800 : ESC % n'en prend qu'un", int(e.headX()), 24);
        send(p, {0x0D, 0x1B, 'M', 0x0F}); text(p, "A");
        check("FX-80 : l'élite masque le condensé", int(p.headX()), 20);
        send(e, {0x0D, 0x1B, 'M', 0x0F}); text(e, "A");
        check("EX-800 : élite et condensé, 20 cpi", int(e.headX()), 12);
        check("FX-80 : pas de gras en élite", inked("fx80", {0x1B, 'M', 0x1B, 'E'}), inked("fx80", {0x1B, 'M'}));
        check("FX-80 : pas de gras en condensé", inked("fx80", {0x0F, 0x1B, 'E'}), inked("fx80", {0x0F}));
        check("FX-80 : exposant en double frappe",
              inked("fx80", {0x1B, 'S', 0}), inked("fx80", {0x1B, 'S', 0, 0x1B, 'G'}));
        EscpPrinter u;
        send(u, {0x1B, '-', 1}); text(u, " ");
        check("FX-80 : souligné sous la neuvième rangée", ink(u, 10, 27) > 0 && ink(u, 10, 24) == 0, 1);
        EscpPrinter v; v.setModel("ex800");
        send(v, {0x1B, '-', 1}); text(v, " ");
        check("EX-800 : souligné sur la neuvième aiguille", ink(v, 10, 24) > 0 && ink(v, 10, 27) == 0, 1);
        // DEL, $FF, CAN.
        EscpPrinter one, d;
        text(one, "A"); text(d, "AB");
        send(d, {0x7F});
        check("DEL : le B est ôté", d.page().ink == one.page().ink, 1);
        check("DEL : la tête recule", int(d.headX()), 24);
        text(d, "C"); send(d, {0xFF});
        check("$FF vaut DEL", d.page().ink == one.page().ink && int(d.headX()) == 24, 1);
        send(d, {0x7F, 0x7F});
        check("tout effacé : feuille blanche", d.pageDirty(), 0);
        check("tout effacé : tête à la marge", int(d.headX()), 0);
        text(d, "A"); send(d, {0x09, 0x7F});
        check("DEL sans effet après HT", int(d.headX()), 192);
        check("… le A reste", d.pageDirty(), 1);
        EscpPrinter k;
        text(k, "A"); send(k, {0x0D, 0x1B, 'M'}); text(k, "XY"); send(k, {0x1B, 'K', 1, 0, 0xFF, 0x18});
        check("CAN : la ligne non frappée disparaît, la frappée reste", k.page().ink == one.page().ink, 1);
        check("CAN : retour à la marge", int(k.headX()), 0);
        text(k, "A");
        check("CAN ne touche pas aux réglages", int(k.headX()), 20);
        EscpPrinter j; j.setModel("jx80");
        send(j, {0x1B, 'r', 4}); text(j, "A"); send(j, {0x18});
        bool clean = true;
        for (uint8_t b : j.page().bands) clean = clean && b == 0;
        check("CAN efface aussi les bandes de couleur", clean, 1);
        // ESC 6 / ESC 7.
        EscpPrinter h;
        send(h, {0x1B, '6', 0x8D, 0x80, 0xFF});
        check("ESC 6 : $80-$9F et $FF sont des caractères", int(h.headX()), 72);
        send(h, {0x1B, '7', 0x8D});
        check("ESC 7 : $8D redevient CR", int(h.headX()), 0);
        EscpPrinter l; l.setModel("lx800");
        send(l, {0x1B, '6'}); text(l, "A"); send(l, {0x8D});
        check("LX-800 : ESC 6 sans effet avec la table italique", int(l.headX()), 0);
    }
    {   // Couleur (ESC r, C-194) : JX-80 et EX-800.
        EscpPrinter p; p.setModel("jx80");
        auto colorOf = [&](int n) {
            EscpPrinter q; q.setModel("jx80");
            send(q, {0x1B, 'r', n, 0x1B, 'K', 1, 0, 0x80});
            return q.page().argb(std::size_t(EscpPrinter::kLeftEdge)) & 0xFFFFFF;
        };
        check("ESC r 0 : noir", colorOf(0), 0x000000);
        check("ESC r 1 : magenta", colorOf(1), 0xFF00FF);
        check("ESC r 2 : cyan", colorOf(2), 0x00FFFF);
        check("ESC r 3 : violet", colorOf(3), 0x0000FF);
        check("ESC r 4 : jaune", colorOf(4), 0xFFFF00);
        check("ESC r 5 : rouge", colorOf(5), 0xFF0000);
        check("ESC r 6 : vert", colorOf(6), 0x00FF00);
        check("ESC r 7 : hors plage, le noir reste", colorOf(7), 0x000000);
        send(p, {0x1B, 'r', 4, 0x1B, 'K', 1, 0, 0x80, 0x0D, 0x1B, 'r', 2, 0x1B, 'K', 1, 0, 0x80});
        check("jaune puis cyan au même endroit : vert",
              p.page().argb(std::size_t(EscpPrinter::kLeftEdge)) & 0xFFFFFF, 0x00FF00);
        check("papier : blanc", p.page().argb(0) & 0xFFFFFF, 0xFFFFFF);
        EscpPrinter l; l.setModel("lx800");
        check("ruban noir : pas de plan de couleur", l.page().bands.size(), 0);
        send(l, {0x1B, 'K', 1, 0, 0x80});
        check("ruban noir : point noir", l.page().argb(std::size_t(EscpPrinter::kLeftEdge)) & 0xFFFFFF, 0x000000);
    }
    {   // Qualité courrier, espacement, taquets, marge du bas, sauts.
        auto inked = [&](const char* model, std::initializer_list<int> before) {
            EscpPrinter p; p.setModel(model);
            send(p, before);
            text(p, "H");
            return area(p, 0, 0, 60, 30);
        };
        check("LX-800 : ESC x 1 dépose plus d'encre", inked("lx800", {0x1B, 'x', 1}) > inked("lx800", {}), 1);
        check("LX-800 : ESC x 0 revient au brouillon", inked("lx800", {0x1B, 'x', 1, 0x1B, 'x', 0}), inked("lx800", {}));
        check("ESC x '1' (49) vaut 1", inked("lx800", {0x1B, 'x', 49}), inked("lx800", {0x1B, 'x', 1}));
        check("pas de double frappe en qualité courrier (C-94)",
              inked("lx800", {0x1B, 'x', 1, 0x1B, 'G'}), inked("lx800", {0x1B, 'x', 1}));
        EscpPrinter s; s.setModel("ex800");
        send(s, {0x1B, ' ', 6}); text(s, "AB");
        check("ESC SP 6 : 6/120 de pouce par caractère", int(s.headX()), 2 * (24 + 12));
        EscpPrinter t;
        send(t, {0x09});
        check("HT : taquet par défaut à la colonne 8", int(t.headX()), 192);
        send(t, {0x1B, 'D', 5, 20, 0, 0x0D, 0x09});
        check("ESC D 5 20 : premier taquet", int(t.headX()), 120);
        send(t, {0x09});
        check("ESC D 5 20 : second taquet", int(t.headX()), 480);
        send(t, {0x09});
        check("HT sans taquet suivant : ignoré", int(t.headX()), 480);
        send(t, {0x0D, 0x1B, 'M', 0x09});
        check("changer de pas ne déplace pas les taquets", int(t.headX()), 120);
        send(t, {0x1B, 'D', 0, 0x0D, 0x09});
        check("ESC D NUL : plus aucun taquet", int(t.headX()), 0);
        EscpPrinter b;
        unsigned pages = 0;
        b.setPageSink([&](const EscpPrinter::Page&, unsigned n) { pages = n; });
        send(b, {0x1B, 'N', 6});                     // six lignes de marge en bas : un pouce
        text(b, "A");
        for (int i = 0; i < 59; ++i) send(b, {0x0A});
        check("ESC N 6 : la 60e ligne tient encore", pages, 0);
        send(b, {0x0A});
        check("ESC N 6 : la 61e passe à la feuille suivante", pages, 1);
        check("… en haut de page", b.headY(), 0);
        EscpPrinter r; r.setModel("rx80");
        send(r, {0x1B, 'f', 0, 5});
        check("RX-80 : ESC f 0 5 avance de cinq espaces", int(r.headX()), 120);
        send(r, {0x1B, 'f', 1, 3});
        check("RX-80 : ESC f 1 3 saute trois lignes", r.headY(), 108);
        check("… et revient à la marge", int(r.headX()), 0);
        send(r, {0x1B, 'e', 0, 4, 0x09});
        check("RX-80 : ESC e 0 4 pose un taquet toutes les quatre colonnes", int(r.headX()), 96);
        // [B] Epson, manuel FX-100 (1983), p. 293 : toujours en pica, même en condensé (SI).
        send(r, {0x0D, 0x0F, 0x1B, 'e', 0, 4, 0x09});
        check("RX-80 : ESC e compte en pica quel que soit le pas", int(r.headX()), 96);
    }
    std::printf("[escp-printer] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
