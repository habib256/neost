// StateArchive.hpp — sérialiseur symétrique des save-states : UNE méthode `serialize(StateArchive&)` par composant
// sert les deux sens, l'ordre save/load ne peut pas se désynchroniser. Format binaire brut, boutisme de l'hôte : les
// save-states ne sont pas portables entre architectures.
// (c) 2026 VERHILLE Arnaud — projet NeoST.
#pragma once
#include "util/Log.hpp"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <type_traits>
#include <vector>

class StateArchive {
public:
    static StateArchive saver(std::vector<uint8_t>& out) {
        StateArchive a; a.loading_ = false; a.out_ = &out; return a;
    }
    static StateArchive saver(uint8_t* out, size_t capacity) {
        StateArchive a;
        a.fixed_ = out;
        a.capacity_ = capacity;
        return a;
    }
    // Même parcours et mêmes invariants qu'une sauvegarde, sans toucher aux octets.
    static StateArchive sizer() {
        StateArchive a;
        a.sizing_ = true;
        return a;
    }
    static StateArchive loader(const uint8_t* p, size_t n) {
        StateArchive a; a.loading_ = true; a.in_ = p; a.inEnd_ = p + n; return a;
    }

    // Copie de secours d'un chargement (Machine::loadStateBody_) : octets de la machine vivante, au besoin au milieu
    // d'une instruction garée ou dans un état que les contrôles refuseraient. ⚠ Rendus sans contrôle : un refus
    // laisserait la machine à moitié restaurée.
    static StateArchive backupSaver(std::vector<uint8_t>& out) {
        StateArchive a = saver(out); a.checked_ = false; return a;
    }
    static StateArchive backupLoader(const uint8_t* p, size_t n) {
        StateArchive a = loader(p, n); a.checked_ = false; return a;
    }
    // Essai : le flux entier se lit et se contrôle comme un chargement, mais ce qui ne
    // se défait pas (handles de fichiers hôtes, GemdosHd) n'est pas engagé.
    static StateArchive trialLoader(const uint8_t* p, size_t n) {
        StateArchive a = loader(p, n); a.trial_ = true; return a;
    }

    // État d'une machine neuve versé dans la session perdue (Machine::restartLostSession_) :
    // sans contrôle, et sans l'identité des médias, qui restent ceux de la session.
    static StateArchive blankSaver(std::vector<uint8_t>& out) {
        StateArchive a = backupSaver(out); a.blank_ = true; return a;
    }
    static StateArchive blankLoader(const uint8_t* p, size_t n) {
        StateArchive a = backupLoader(p, n); a.blank_ = true; return a;
    }

    bool loading() const { return loading_; }
    bool sizing() const { return sizing_; }
    bool ok()      const { return ok_; }
    bool trial()   const { return trial_; }
    bool backup()  const { return !checked_; }
    bool blank()   const { return blank_; }
    bool consumed() const { return in_ == inEnd_; }
    // Étiquette du premier contrôle manqué (nullptr si aucun).
    const char* rejected() const { return rejected_; }

    // Échec d'I/O hôte également possible pendant une sauvegarde.
    void fail(const char* what) {
        if (ok_) neost::log::err("[save-state] %s\n", what);
        ok_ = false;
    }

    // Valide un invariant, dans les DEUX sens. Chargement : un champ hors bornes (fichier forgé ou corrompu passé le
    // CRC) met l'archive en échec, Machine::loadState rejoue le backup. Sauvegarde : l'état que le chargement
    // refuserait n'est pas écrit, saveState échoue (sans journal ici : l'anticipation sauve à chaque trame). Un
    // contrôle sous `if (ar.loading())` reste propre au chargement.
    // `what` : étiquette de l'invariant, journalisée au premier échec ; sans elle, une garde trop stricte est
    // indiscernable d'un fichier corrompu.
    void check(bool cond, const char* what = nullptr) {
        if (!checked_ || cond) return;
        if (ok_) rejected_ = what ? what : "(unlabelled)";
        if (ok_ && loading_) neost::log::err("[save-state] invariant rejected: %s\n",
                                 what ? what : "(unlabelled)");
        ok_ = false;
    }

    // Taille écrite jusqu'ici (mode save uniquement — diagnostic NEOST_STATE_MAP).
    size_t saveSize() const { return out_ ? out_->size() : written_; }
    uint8_t* saveData() const { return out_ ? out_->data() : fixed_; }

    // Réserve une portion du flux à remplir directement (bases des disques durs).
    uint8_t* appendBytes(size_t n) {
        if (!ok_) return nullptr;
        const size_t start = saveSize();
        if (out_) {
            out_->resize(start + n);
        } else {
            if (n > capacity_ - written_) { ok_ = false; return nullptr; }
            written_ += n;
        }
        return saveData() + start;
    }

    // Transfère n octets bruts (save : append ; load : lit, borne vérifiée).
    void raw(void* p, size_t n) {
        if (n == 0) return;
        // Mesure (sizing_) : p peut être nul. Ailleurs, n octets sans tampon ne sont jamais voulus (GCC 16 ne voit
        // pas que n > 0 suppose un tampon : -Wnonnull).
        if (sizing_) { written_ += n; return; }
        if (!p) { ok_ = false; return; }
        if (loading_) {
            if (n > static_cast<size_t>(inEnd_ - in_)) { ok_ = false; return; }
            std::memcpy(p, in_, n);
            in_ += n;
        } else if (out_) {
            const uint8_t* c = static_cast<const uint8_t*>(p);
            out_->insert(out_->end(), c, c + n);
        } else if (uint8_t* dst = appendBytes(n)) {
            std::memcpy(dst, p, n);
        }
    }

    // Normalise des booléens APRÈS une lecture en bloc : à appeler sur chaque bool membre d'un agrégat sérialisé d'un
    // seul `raw()`, que `operator()` ne peut pas atteindre. Sans effet à l'écriture, format inchangé.
    // Agrégats non-tableaux sérialisés en bloc, énumérés PAR LE COMPILATEUR (`static_assert(!std::is_class_v<T>)`
    // temporaire ; le grep en manque) :
    //   · Scc::Chn              → 3 bool             → fixBools (Scc.hpp)
    //   · Fpu                   → 2 bool             → fixBools (Fpu.hpp)
    //   · StePads               → 3 bool             → fixBools (StePads.hpp)
    //   · Bus::MegaSteCache     → aucun bool         → rien à faire
    //   · Scu                   → aucun bool         → rien à faire
    // Tout le reste est un `std::array` de scalaires. ⚠ Un agrégat AJOUTÉ plus tard ne sera signalé par rien :
    // refaire l'énumération au compilateur le jour où l'on sérialise une nouvelle struct.
    template <class... B>
    void fixBools(B&... bs) {
        static_assert((std::is_same_v<B, bool> && ...), "fixBools : booléens seulement");
        if (!loading_) return;
        // Relire la REPRÉSENTATION OBJET est défini ; lire le bool lui-même ne l'est
        // pas quand son octet vaut autre chose que 0 ou 1.
        ((void)[](bool& b) { unsigned char c; std::memcpy(&c, &b, 1); b = (c != 0); }(bs), ...);
    }

    // Un scalaire/POD (uint32_t, int64_t, bool, un struct trivial…).
    template <class T>
    void operator()(T& v) {
        static_assert(std::is_trivially_copyable_v<T>, "StateArchive : type non trivial");
        raw(&v, sizeof v);
        if constexpr (std::is_same_v<T, bool>) {
            // Normalisation : un `bool` dont l'octet vaut autre chose que 0 ou 1 est un COMPORTEMENT INDÉFINI (`if (b)`
            // et `if (!b)` peuvent être pris tous les deux) ; un .state forgé suffit à le poser. Format inchangé.
            // ⚠ Ne couvre que les `bool` passés SEULS. Un bool MEMBRE d'un agrégat copié en bloc (`ar(chn_[0])`,
            // `ar(fpu)`, `ar(stePads)`) n'est pas vu, `T` valant la struct ; C++17 n'a pas de réflexion : ces sites
            // appellent `fixBools()` juste après leur lecture en bloc.
            static_assert(sizeof(bool) == 1, "bool non tenu sur 1 octet : format à revoir");
            if (loading_) {
                unsigned char b;                 // relire la représentation objet est
                std::memcpy(&b, &v, 1);          // défini, contrairement à lire le bool
                v = (b != 0);
            }
        }
    }

    // Un tableau C d'éléments POD (ex. due_[SRC_COUNT], reg.d[8]).
    template <class T, size_t N>
    void arr(T (&v)[N]) { raw(v, sizeof v); }

    // Un vector<uint8_t> de taille variable (préfixé par sa longueur) — ex. la RAM.
    void vec(std::vector<uint8_t>& v) {
        uint32_t n = static_cast<uint32_t>(v.size());
        (*this)(n);
        if (loading_) {
            // Borne AVANT resize : un préfixe corrompu (0xFFFFFFFF) ne doit pas allouer plus que les octets restants.
            if (!ok_ || n > static_cast<size_t>(inEnd_ - in_)) { ok_ = false; return; }
            v.resize(n);
        }
        raw(v.data(), v.size());
    }

    // Un vector<T> dont chaque élément est sérialisé CHAMP PAR CHAMP via `each(ar, e)`. OBLIGATOIRE pour les structs
    // à padding (SyncWrite, GlueLine, ColorWrite, DmaEvent, RegEvent…) : podVec copierait leurs octets de padding NON
    // INITIALISÉS, et --save-state-test comme le CRC divergeraient sur des octets morts. `elemBytes` = taille
    // sérialisée MINIMALE d'un élément, pour borner l'allocation face à un préfixe corrompu.
    template <class T, class F>
    void objVec(std::vector<T>& v, size_t elemBytes, F&& each) {
        uint32_t n = static_cast<uint32_t>(v.size());
        (*this)(n);
        if (loading_) {
            const uint64_t need = static_cast<uint64_t>(n) * elemBytes;
            if (!ok_ || need > static_cast<uint64_t>(inEnd_ - in_)) { ok_ = false; return; }
            v.resize(n);
        }
        for (T& e : v) { each(*this, e); if (!ok_) return; }
    }

    // Un vector<T> d'éléments POD (taille préfixée), ex. les écritures horodatées du YM2149 et du son DMA
    // (vidées à chaque trame, donc souvent vides à la sauvegarde, sérialisées par sûreté).
    // ⚠ RÉSERVÉ aux T SANS padding interne (sizeof(T) == somme des membres), sinon objVec.
    template <class T>
    void podVec(std::vector<T>& v) {
        static_assert(std::is_trivially_copyable_v<T>, "podVec : élément non trivial");
        uint32_t n = static_cast<uint32_t>(v.size());
        (*this)(n);
        if (loading_) {
            // Même garde que vec(), calculée en 64 bits : pas de débordement.
            const uint64_t need = static_cast<uint64_t>(n) * sizeof(T);
            if (!ok_ || need > static_cast<uint64_t>(inEnd_ - in_)) { ok_ = false; return; }
            v.resize(n);
        }
        raw(v.data(), sizeof(T) * v.size());
    }

private:
    bool loading_ = false;
    bool sizing_  = false;
    bool ok_      = true;
    bool checked_ = true;                    // faux : copie de secours, sans contrôle
    bool trial_   = false;                   // cf. trialLoader
    bool blank_   = false;                   // cf. blankSaver
    const char* rejected_ = nullptr;
    std::vector<uint8_t>* out_ = nullptr;   // mode save
    uint8_t* fixed_ = nullptr;             // mode save dans un tampon fourni par l'appelant
    size_t capacity_ = 0, written_ = 0;
    const uint8_t* in_    = nullptr;         // mode load
    const uint8_t* inEnd_ = nullptr;
};
