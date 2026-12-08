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
    std::printf("[escp-printer] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
