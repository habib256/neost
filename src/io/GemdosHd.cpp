// =============================================================================
//  GemdosHd.cpp — Émulation « disque dur GEMDOS » (port de Hatari gemdos.c).
//
//  Port fidèle de extern/hatari/src/gemdos.c (+ cpu/hatari-glue.c OpCode_* et
//  cart_asm.s/cartData.c). Les simplifications par rapport à Hatari :
//   - bUseTos est TOUJOURS vrai (NeoST exécute toujours un TOS/EmuTOS) → les
//     chemins « mode test sans TOS » sont omis ;
//   - partitions ACSI prises en compte pour décaler un dossier simple ;
//     contrôleurs SCSI/IDE hors des machines supportées ;
//   - autostart INF porté sans la surcharge de résolution (#E recopiée telle
//     quelle) ; pas de symboles debug ;
//   - conversion de jeu de caractères et write-protect désactivées par défaut.
//  La LOGIQUE de redirection (chemins, handles, DTA, Pexec) est portée 1:1.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "io/GemdosHd.hpp"
#include "util/Env.hpp"
#include "util/Utf8Io.hpp"
#include "util/Log.hpp"
#include "core/Bus.hpp"
#include "util/HostPath.hpp"
#include "util/StatePath.hpp"
#include "core/Cpu68k.hpp"
#include "core/StateArchive.hpp"

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <algorithm>
#include <atomic>
#include <chrono>

#include <dirent.h>
#include <sys/stat.h>
#if defined(__unix__) || defined(__APPLE__)
#include <sys/statvfs.h>       // Dfree : espace réel du disque hôte (cf. gemDFree)
#endif
#include <unistd.h>
#include <utime.h>
#include <filesystem>          // canonical() : il n'y a pas de realpath()
#if (defined(__APPLE__) || defined(__linux__)) && !defined(__EMSCRIPTEN__)
#include <sys/xattr.h>         // attributs TOS persistés (cf. hostAttrRead)
#define GEMDOS_HOST_XATTR 1
#endif
#include <fstream>             // auto-test du bac à sable (fichier témoin)
#include <memory>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX               // sinon windows.h définit min()/max() en MACROS et
#endif                         // casse les std::min / std::max du fichier
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>           // GetDiskFreeSpaceExW (Dfree), faute de statvfs
// MinGW n'a pas les bits de permission « groupe » et « autres » : sous Windows il
// n'existe qu'un attribut « lecture seule », que le CRT dérive du bit propriétaire.
// On les définit à 0 pour que les masques ci-dessous restent lisibles tels quels
// (mode & 0 = 0 : neutre, ce qui est exactement la sémantique de l'hôte).
#ifndef S_IRGRP
#define S_IRGRP 0
#endif
#ifndef S_IROTH
#define S_IROTH 0
#endif
#ifndef S_IWGRP
#define S_IWGRP 0
#endif
#ifndef S_IWOTH
#define S_IWOTH 0
#endif
#ifndef S_IRWXG
#define S_IRWXG 0
#endif
#ifndef S_IRWXO
#define S_IRWXO 0
#endif
#ifndef S_IRWXU
#define S_IRWXU (S_IRUSR | S_IWUSR | S_IXUSR)
#endif
// MinGW : les constantes de access() s'appellent autrement ; on les ramène à la forme
// POSIX. Les appels de fichiers passent par neost::u8 (util/Utf8Io.hpp), qui prend les
// variantes larges du CRT (_wmkdir, _waccess…) : chemins UTF-8, et mkdir sans mode.
#include <direct.h>            // _getcwd
#include <io.h>                // _access
#ifndef F_OK
#define F_OK 0
#endif
#ifndef W_OK
#define W_OK 2
#endif
#ifndef R_OK
#define R_OK 4
#endif
#endif

// -----------------------------------------------------------------------------
//  Octets assemblés de la cartouche système (cart_asm.s → cartData.c d'Hatari).
//  Contient : en-tête cartouche (magic $ABCDEF42 + C-INIT vers sys_init), le
//  nouveau vecteur GEMDOS (new_gemdos), le gestionnaire Pexec et sys_init. Les
//  opcodes magiques 8/9/10 y sont interceptés par Cpu68k::run.
//  Divergence NeoST : le programme info visible sur le bureau (icône cartouche)
//  s'appelle NEOST.TOS et affiche les raccourcis NeoST (accents = jeu de
//  caractères Atari ST). Regénéré : C-NAME (+$18), C-BSIZ (+$14), texte (+$76) ;
//  code et adresses $FA0024/$FA002A (CART_OLDGEMDOS/CART_GEMDOS) inchangés.
//  Divergence NeoST (2026-11-11) : l'échec du chargement après l'opcode PEXEC ($48)
//  saute (bra.w, puis NOP jusqu'à $57) vers une routine ajoutée en fin, assemblée à
//  la main : cleanup ($246) rend Mfree(p_env) PUIS Mfree(basepage). Hatari ne rendait
//  que la basepage : l'environnement créé par Pexec 5/7 restait au parent (14 octets
//  par échec, [C] TOS 1.04/2.06/EmuTOS exécutés : Malloc(-1) inchangé après un
//  Pexec 0 refusé depuis A:).
//      2F00 2F08 2F28002C 3F3C0049 4E41 5C8F 3F3C0049 4E41 5C8F 201F 4E73
// -----------------------------------------------------------------------------
static const uint8_t Cart_data[] = {
0xab,0xcd,0xef,0x42,0x00,0x00,0x00,0x00,0x08,0xfa,0x00,0x58,0x00,0xfa,0x00,0x5e,
0x58,0x00,0x32,0x29,0x00,0x00,0x01,0xe7,0x4e,0x45,0x4f,0x53,0x54,0x2e,0x54,0x4f,
0x53,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0c,0x00,0x08,0x69,0x0a,0x66,0x02,
0x4e,0x73,0x2f,0x3a,0xff,0xf0,0x4e,0x75,0x4e,0x41,0x4f,0xef,0x00,0x10,0x4a,0x80,
0x6b,0xee,0x00,0x09,0x69,0xec,0x67,0xe8,0x60,0x00,0x01,0xfc,0x4e,0x71,0x4e,0x71,
0x4e,0x71,0x4e,0x71,0x4e,0x71,0x4e,0x71,0xa0,0x00,0x00,0x0a,0x4e,0x75,0x48,0x7a,
0x00,0x16,0x3f,0x3c,0x00,0x09,0x4e,0x41,0x5c,0x8f,0x3f,0x3c,0x00,0x07,0x4e,0x41,
0x54,0x8f,0x42,0x67,0x4e,0x41,0x1b,0x45,0x0d,0x0a,0x20,0x20,0x20,0x20,0x20,0x20,
0x20,0x20,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,
0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x0d,0x0a,0x20,0x20,
0x20,0x20,0x20,0x20,0x20,0x20,0x4e,0x65,0x6f,0x53,0x54,0x20,0x3a,0x20,0x72,0x61,
0x63,0x63,0x6f,0x75,0x72,0x63,0x69,0x73,0x20,0x63,0x6c,0x61,0x76,0x69,0x65,0x72,
0x0d,0x0a,0x20,0x20,0x20,0x20,0x20,0x20,0x20,0x20,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,
0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,0x3d,
0x3d,0x3d,0x3d,0x3d,0x0d,0x0a,0x0d,0x0a,0x20,0x43,0x6c,0x69,0x63,0x20,0x64,0x61,
0x6e,0x73,0x20,0x6c,0x27,0x82,0x63,0x72,0x61,0x6e,0x20,0x3a,0x20,0x63,0x61,0x70,
0x74,0x75,0x72,0x65,0x20,0x6c,0x61,0x20,0x73,0x6f,0x75,0x72,0x69,0x73,0x0d,0x0a,
0x20,0x20,0x20,0x20,0x20,0x28,0x6c,0x65,0x20,0x63,0x75,0x72,0x73,0x65,0x75,0x72,
0x20,0x47,0x45,0x4d,0x20,0x73,0x75,0x69,0x74,0x20,0x6c,0x61,0x20,0x73,0x6f,0x75,
0x72,0x69,0x73,0x29,0x0d,0x0a,0x20,0x53,0x75,0x70,0x70,0x72,0x20,0x28,0x44,0x45,
0x4c,0x29,0x20,0x3a,0x20,0x6c,0x69,0x62,0x8a,0x72,0x65,0x20,0x6c,0x61,0x20,0x73,
0x6f,0x75,0x72,0x69,0x73,0x0d,0x0a,0x20,0x46,0x31,0x31,0x20,0x3a,0x20,0x82,0x6d,
0x75,0x6c,0x61,0x74,0x69,0x6f,0x6e,0x20,0x6a,0x6f,0x79,0x73,0x74,0x69,0x63,0x6b,
0x20,0x61,0x75,0x20,0x63,0x6c,0x61,0x76,0x69,0x65,0x72,0x0d,0x0a,0x20,0x20,0x20,
0x20,0x20,0x28,0x66,0x6c,0x8a,0x63,0x68,0x65,0x73,0x20,0x2b,0x20,0x43,0x74,0x72,
0x6c,0x20,0x64,0x72,0x6f,0x69,0x74,0x2c,0x20,0x70,0x6f,0x72,0x74,0x20,0x31,0x29,
0x0d,0x0a,0x0d,0x0a,0x20,0x4c,0x65,0x20,0x72,0x65,0x73,0x74,0x65,0x20,0x70,0x61,
0x73,0x73,0x65,0x20,0x70,0x61,0x72,0x20,0x6c,0x61,0x20,0x62,0x61,0x72,0x72,0x65,
0x20,0x64,0x65,0x20,0x6d,0x65,0x6e,0x75,0x73,0x0d,0x0a,0x20,0x28,0x64,0x69,0x73,
0x71,0x75,0x65,0x74,0x74,0x65,0x2c,0x20,0x63,0x61,0x72,0x74,0x6f,0x75,0x63,0x68,
0x65,0x2c,0x20,0x6a,0x6f,0x79,0x73,0x74,0x69,0x63,0x6b,0x2c,0x0d,0x0a,0x20,0x76,
0x6f,0x6c,0x75,0x6d,0x65,0x2e,0x2e,0x2e,0x29,0x20,0x65,0x74,0x20,0x6c,0x61,0x20,
0x66,0x65,0x6e,0x88,0x74,0x72,0x65,0x20,0x43,0x50,0x55,0x20,0x70,0x6f,0x75,0x72,
0x0d,0x0a,0x20,0x6c,0x65,0x20,0x62,0x6f,0x75,0x74,0x6f,0x6e,0x20,0x52,0x65,0x73,
0x65,0x74,0x2e,0x0d,0x0a,0x20,0x51,0x75,0x69,0x74,0x74,0x65,0x72,0x20,0x3a,0x20,
0x66,0x65,0x72,0x6d,0x65,0x72,0x20,0x6c,0x61,0x20,0x66,0x65,0x6e,0x88,0x74,0x72,
0x65,0x2e,0x0d,0x0a,0x00,0x00,0x2f,0x00,0x2f,0x08,0x2f,0x28,0x00,0x2c,0x3f,0x3c,
0x00,0x49,0x4e,0x41,0x5c,0x8f,0x3f,0x3c,0x00,0x49,0x4e,0x41,0x5c,0x8f,0x20,0x1f,
0x4e,0x73,
};

// Chemins de l'hôte : UNE définition pour tout NeoST (cf. util/HostPath.hpp).
namespace hostpath = neost::hostpath;

// -----------------------------------------------------------------------------
//  Constantes GEMDOS (gemdos_defines.h) et helpers de chemin/conversion.
//  [B] Codes −32 à −66 : GEMDOS Reference Manual (Atari, 7 mars 1990), p. PDF 14.
// -----------------------------------------------------------------------------
namespace {
[[maybe_unused]] constexpr int GEMDOS_EOK=0, GEMDOS_ERROR=-1, GEMDOS_E_SEEK=-6,
  GEMDOS_EWRPRO=-13, GEMDOS_EINVFN=-32, GEMDOS_EFILNF=-33, GEMDOS_EPTHNF=-34,
  GEMDOS_ENHNDL=-35, GEMDOS_EACCDN=-36, GEMDOS_ENSMEM=-39, GEMDOS_EDRIVE=-46,
  GEMDOS_ENSAME=-48, GEMDOS_ENMFIL=-49, GEMDOS_ERANGE=-64, GEMDOS_EINTRN=-65, GEMDOS_EPLFMT=-66;

// Noms pour la trace NEOST_GEMDOS_TRACE (appels « fichier » ≥ 0x36 et codes d'erreur TOS).
static const char* gemdosCallName(uint16_t call) {
    switch (call) {
    case 0x36: return "Dfree";   case 0x39: return "Dcreate"; case 0x3a: return "Ddelete";
    case 0x3b: return "Dsetpath"; case 0x3c: return "Fcreate"; case 0x3d: return "Fopen";
    case 0x3e: return "Fclose";  case 0x3f: return "Fread";   case 0x40: return "Fwrite";
    case 0x41: return "Fdelete"; case 0x42: return "Fseek";   case 0x43: return "Fattrib";
    case 0x44: return "Mxalloc"; case 0x45: return "Fdup";    case 0x46: return "Fforce";
    case 0x47: return "Dgetpath";
    case 0x48: return "Malloc";  case 0x49: return "Mfree";   case 0x4a: return "Mshrink";
    case 0x4b: return "Pexec";   case 0x4c: return "Pterm";   case 0x4e: return "Fsfirst";
    case 0x4f: return "Fsnext";  case 0x56: return "Frename"; case 0x57: return "Fdatime";
    default:   return "?";
    }
}
static const char* gemdosErrorName(int32_t d0) {   // « » si ce n'est pas un code d'erreur
    switch (d0) {
    case GEMDOS_ERROR:  return " (ERROR)";  case GEMDOS_E_SEEK: return " (E_SEEK)";
    case GEMDOS_EWRPRO: return " (EWRPRO)"; case GEMDOS_EINVFN: return " (EINVFN)";
    case GEMDOS_EFILNF: return " (EFILNF)"; case GEMDOS_EPTHNF: return " (EPTHNF)";
    case GEMDOS_ENHNDL: return " (ENHNDL)"; case GEMDOS_EACCDN: return " (EACCDN)";
    case -37:           return " (EIHNDL)"; case GEMDOS_ENSMEM: return " (ENSMEM)";
    case GEMDOS_EDRIVE: return " (EDRIVE)"; case GEMDOS_ENMFIL: return " (ENMFIL)";
    case GEMDOS_ERANGE: return " (ERANGE)"; case GEMDOS_EINTRN: return " (EINTRN)";
    case GEMDOS_EPLFMT: return " (EPLFMT)";
    default:            return "";
    }
}

constexpr uint8_t FA_READONLY=0x01, FA_HIDDEN=0x02, FA_SYSTEM=0x04, FA_VOLUME=0x08, FA_DIR=0x10, FA_ARCHIVE=0x20;
constexpr int IGNORED_FILE_ATTRIBS = FA_ARCHIVE | FA_READONLY;   // 0x21

constexpr char PATHSEP = hostpath::SEP;   // séparateur interne commun (util/HostPath)
constexpr char INVALID_CHAR = '+';

constexpr uint16_t SR_OVERFLOW = 0x0002, SR_ZERO = 0x0004, SR_SUPERMODE = 0x2000;

inline bool isVolumeLabel(int x) { return ((x & ~IGNORED_FILE_ATTRIBS) == FA_VOLUME); }

// Date/heure hôte → format GEMDOS (timeword/dateword), port de GemDOS_DateTime2Tos.
void dateTime2Tos(time_t t, uint16_t& timeword, uint16_t& dateword) {
    struct tm* x = localtime(&t);
    if (!x) { dateword = 1 | (1 << 5); timeword = 0; return; }   // 1980-01-01
    timeword = (x->tm_sec >> 1) | (x->tm_min << 5) | (x->tm_hour << 11);
    dateword = x->tm_mday | ((x->tm_mon + 1) << 5)
             | (((x->tm_year - 80 > 0) ? x->tm_year - 80 : 0) << 9);
}

// Format GEMDOS → date/heure hôte (heure LOCALE, inverse de dateTime2Tos).
time_t tos2Time(uint16_t tw, uint16_t dw) {
    struct tm ts {};
    ts.tm_sec  = (tw & 0x1F) << 1;
    ts.tm_min  = (tw & 0x7E0) >> 5;
    ts.tm_hour = (tw & 0xF800) >> 11;
    ts.tm_mday = (dw & 0x1F);
    ts.tm_mon  = ((dw & 0x1E0) >> 5) - 1;
    ts.tm_year = ((dw & 0xFE00) >> 9) + 80;
    ts.tm_isdst = -1;
    return mktime(&ts);
}

// Attribut hôte → GEMDOS (GemDOS_ConvertAttribute).
uint8_t convertAttribute(mode_t mode, const char* path) {
    uint8_t a = 0;
    if (S_ISDIR(mode)) a |= FA_DIR;
    if (!(mode & S_IWUSR) || neost::u8::access(path, W_OK) != 0) a |= FA_READONLY;
    return a;
}

// Fichier hôte portant l'attribut GEMDOS « lecture seule » (pas un dossier, non inscriptible).
static bool hostFileReadOnly(const std::string& host) {
    struct stat st;
    if (neost::u8::stat(host.c_str(), &st) != 0 || S_ISDIR(st.st_mode)) return false;
    return (convertAttribute(st.st_mode, host.c_str()) & FA_READONLY) != 0;
}

// Date du dossier qui CONTIENT une entrée que l'invité crée, détruit ou renomme. Sur la
// FAT, la date d'un sous-dossier est celle de SON entrée dans le dossier parent, posée par
// Dcreate ; ajouter, retirer ou renommer une entrée DANS ce sous-dossier n'écrit que ses
// propres secteurs, jamais l'entrée qui le décrit. [C] EmuTOS fsdir.c xmkdir (date posée
// une fois, à la création) et fsopnclo.c ixcreat (seule la nouvelle entrée est écrite)
// @ 5679730f ; TOS 1.00 à 2.06 et EmuTOS exécutés (tools/run_gemdos_clock.py : Dcreate,
// changement d'heure, Fcreate dedans, la date du dossier sur A: ne bouge pas). L'hôte,
// lui, met le dossier à son heure à chaque entrée : on la rétablit en sortie d'appel.
// Hors service avec l'heure de l'hôte (hostTime_, convention d'Hatari).
class ParentDirTime {
public:
    ParentDirTime(const std::string& entry, bool on) {
        if (!on) return;
        std::string e = entry;
        while (e.size() > 1 && (e.back() == '/' || e.back() == '\\')) e.pop_back();
        dir_ = std::filesystem::path(e).parent_path();
        std::error_code ec;
        if (!dir_.empty()) time_ = std::filesystem::last_write_time(dir_, ec);
        ok_ = !dir_.empty() && !ec;
    }
    ~ParentDirTime() {
        if (!ok_) return;
        std::error_code ec;
        const auto now = std::filesystem::last_write_time(dir_, ec);
        if (!ec && now != time_) std::filesystem::last_write_time(dir_, time_, ec);
    }
    ParentDirTime(const ParentDirTime&) = delete;
    ParentDirTime& operator=(const ParentDirTime&) = delete;
private:
    std::filesystem::path dir_;
    std::filesystem::file_time_type time_{};
    bool ok_ = false;
};

// errno → code d'erreur GEMDOS (errno2gemdos). etype: false=fichier, true=chemin.
uint32_t errno2gemdos(int error, bool pathType) {
    switch (error) {
    case ENOENT:   if (!pathType) return GEMDOS_EFILNF; /* fallthrough */
    case ENOTDIR:  return GEMDOS_EPTHNF;
    case ENAMETOOLONG: return GEMDOS_EPTHNF;   // chemin de refus de clampToSandbox (composant de 300 car.)
    case ENOTEMPTY: case EEXIST: case EPERM: case EACCES: case EROFS:
        return GEMDOS_EACCDN;
    default:       return GEMDOS_ERROR;
    }
}

// Un caractère du nom HÔTE est-il INVALIDE pour un nom de fichier Atari ? (port de
// Str_Filename_Invalid_Char) : contrôle, * : ? \ / et les points « en trop » (sauf « .. »).
bool filenameInvalidChar(const char* name, int offset) {
    char c = name[offset];
    if (c < 32 || c == 127) return true;
    switch (c) {
        case '*': case ':': case '?': case '\\': case '/': return true;
        case '.': {
            const char* dot = strrchr(name, '.');
            if (dot != name + offset && std::strlen(name) > 2) return true;
            return false;
        }
        default: return false;
    }
}

// Correspondance d'un nom TOS à un masque (fsfirst_match), port 1:1.
// `subdir` : on est dans un SOUS-répertoire (pas la racine du lecteur) → « . » et
// « .. » sont énumérés (cf. Hatari fsfirst_match) ; à la racine, tous les « .* » sont
// ignorés (le root d'un lecteur GEMDOS n'a pas de « . »/« .. »).
// `onlyInvalid` : un « ? » ne matche QUE les caractères invalides pour un nom Atari
// (cf. Str_Filename_Invalid_Char) — utilisé pour la passe « caractère invalide » de
// addPathComponent, distincte de la passe troncature.
bool fsfirst_match(const char* pat, const char* name, bool subdir, bool onlyInvalid = false) {
    const char *dot, *p = pat, *n = name;
    if (name[0] == '.') {
        if (!subdir) return false;                       // racine : ignore tous les .*
        if (strcmp(name, ".") && strcmp(name, "..")) return false;  // sous-rép : garde . et .. seulement
    }
    dot = strrchr(name, '.');
    if (dot && p[0] == '*' && p[1] == 0) return false;  // '*' seul n'inclut pas d'extension
    while (*n) {
        if (*p == '*') { while (*n && n != dot) n++; p++; }
        else if (*p == '?' && *n && (!onlyInvalid || filenameInvalidChar(name, int(n - name)))) { n++; p++; }
        else if (toupper((unsigned char)*p++) != toupper((unsigned char)*n++)) return false;
    }
    while (p[0] == '*') p++;
    if (p[0] == '.' && p[1] == '*') p += 2;
    while (p[0] == '*') p++;
    return (p[0] == 0);
}

// Clippe un nom à 8+3 comme TOS (clip_to_83) ; renvoie la longueur résultante.
int clip_to_83(std::string& name) {
    size_t dot = name.find('.');
    if (dot != std::string::npos) {
        if (name.size() - dot > 4) name.resize(dot + 4);          // extension → 3
        if (dot > 8) name = name.substr(0, 8) + name.substr(dot); // base → 8
        return (int)name.size();
    }
    if (name.size() > 8) name.resize(8);
    return (int)name.size();
}

// Jeu de caractères des noms (0.7.9). Un nom hôte en UTF-8 dont tous les caractères
// existent chez l'Atari se présente au programme avec SES octets (« é » = $82) ; un nom
// Atari à octet ≥ $80 se crée sur l'hôte en UTF-8 (NFC), ce que Windows et macOS
// exigent (≙ [D] hatari/src/gemdos.c:1187, 1417 et 1438 @ 36a8acf0, Str_Filename_Atari2Host
// et Host2Atari, conversion facultative chez Hatari, toujours faite ici). Un nom hôte
// qui n'est pas de l'UTF-8 (dossier écrit en octets bruts sous Linux avant la 0.7.9) ou
// dont un caractère manque au jeu de l'Atari reste tel quel, comme avant : un fichier
// déjà écrit garde le nom sous lequel le programme le connaît.
std::string atariFormOf(const std::string& host) {
    bool high = false;
    for (const char c : host) if ((unsigned char)c >= 0x80) { high = true; break; }
    std::string atari;
    return high && neost::hostpath::utf8ToAtari(host, atari) ? atari : host;
}

// Conversion hôte → Atari pour le nom DTA (Str_Filename_Host2Atari simplifié :
// jeu de caractères (atariFormOf), majuscules, 8+3, caractères invalides → '+').
std::string host2atari(const std::string& src) {
    // Str_Filename_Host2Atari : le premier point de « .. » n'est pas invalide.
    if (src == "..") return src;
    std::string s = atariFormOf(src);
    size_t dot = s.rfind('.');
    if (dot != std::string::npos) {
        if (s.size() - dot > 4) s.resize(dot + 4);
        for (size_t i = 0; i < dot; i++) if (s[i] == '.') s[i] = INVALID_CHAR;
        if (dot > 8) s = s.substr(0, 8) + s.substr(dot);
    } else if (s.size() > 8) {
        s.resize(8);
    }
    for (char& c : s) {
        unsigned char u = (unsigned char)c;
        if (u < 32 || u == 127) { c = INVALID_CHAR; continue; }
        switch (c) {
        // ⚠ PAS '{' / '}' : Str_Filename_Host2Atari les conserve (str.c) — les
        // remplacer rendait le nom listé par Fsfirst inouvrable (le '+' de
        // remplacement ne re-matchait pas le fichier hôte via onlyInvalid).
        case '*': case '/': case ':': case '?': case '\\':
            c = INVALID_CHAR; break;
        default: if (u < 128) c = (char)toupper(u);
        }
    }
    return s;
}

// Chemins de l'HÔTE : une seule définition pour tout NeoST — util/HostPath.
// Ce fichier n'en garde que les adaptateurs de signature (Hatari passe ses chemins
// par référence). La règle « absolu » y est consciente de Windows (lettre de lecteur,
// racine UNC) et EXERÇABLE hors Windows, ce qui manquait quand le lecteur GEMDOS est
// resté mort sur tous les paquets Windows (issue #37) — cf. tests/selftest_logic.cpp.

// File_CleanFileName : retire les '/' de fin (mais en garde si len <= 2).
void cleanFileName(std::string& s) { s = hostpath::stripTrailingSep(s); }

// File_AddSlashToEndFileName.
void addSlash(std::string& s) {
    if (!s.empty() && s.back() != PATHSEP) s.push_back(PATHSEP);
}
bool dirExists(const std::string& p) {
    struct stat b;
    return neost::u8::stat(p.c_str(), &b) == 0 && S_ISDIR(b.st_mode);
}
const char* baseName(const char* path) {
    const char* b = strrchr(path, PATHSEP);
    return b ? b + 1 : path;
}

// File_MakeAbsoluteName : normalise les séparateurs, préfixe le répertoire courant
// si besoin, puis résout « . » et « .. » — cf. util/HostPath (et son auto-test).
void makeAbsoluteName(std::string& fileName) { fileName = hostpath::makeAbsolute(fileName); }
} // namespace

// Canonicalisation PHYSIQUE (realpath, liens résolus) — définie plus bas (scope global
// static, hors namespace anonyme) ; déclarée ici pour que initDrives puisse rendre
// hdEmuDir canonique dès le montage (cf. son usage).
static std::string physicalCanon(const std::string& path);

// -----------------------------------------------------------------------------
//  Construction / cycle de vie
// -----------------------------------------------------------------------------
GemdosHd::GemdosHd(Bus& bus, Cpu68k& cpu) : bus_(bus), cpu_(cpu) {}

GemdosHd::~GemdosHd() { clearAllFileHandles(); clearInfOverride(); }

bool GemdosHd::setDirectory(const std::string& hostDir) {
    if (!dirExists(hostDir)) {
        neost::log::err("[gemdos] folder not found or not a folder: %s\n", hostDir.c_str());
        return false;
    }
    trace_ = neost::env::get("NEOST_GEMDOS_TRACE") != nullptr;
    journalClear();               // un autre dossier : les points d'avant ne le décrivent pas
    // Le dossier monté doit être ABSOLU (comme Configuration_Apply chez Hatari, qui
    // applique File_CleanFileName PUIS File_MakeAbsoluteName avant GemDOS_InitDrives).
    // Gardé relatif, il ne pouvait jamais préfixer le chemin absolu que gemChDir
    // compare : TOUT Dsetpath échouait en EPTHNF, y compris « C:\ » — un installeur
    // qui entre dans un sous-dossier avant d'écrire déversait alors ses fichiers à la
    // racine du lecteur. La GUI masquait le bug (elle résout déjà le chemin), pas le
    // headless (« --gemdos ../rel/dir »).
    std::string absDir = hostDir;
    makeAbsoluteName(absDir);
    // VALIDER AVANT DE DÉTRUIRE : initDrives ferme les fichiers ouverts, purge les DTA
    // et vide la table de lecteurs. L'appeler puis constater « aucun lecteur mappé »
    // laissait le montage PRÉCÉDENT en miettes — un simple dossier disparu (clé USB
    // retirée) suffisait à tuer le C: de la session, sans reset ni retour en arrière.
    if (!initDrives(absDir)) {
        neost::log::err("[gemdos] no available GEMDOS drive from %s (current mount kept)\n", hostDir.c_str());
        return false;
    }
    if (absDir != mountedDirectory_) extraAttr_.clear();   // attributs du montage précédent
    mountedDirectory_ = absDir;
    installSystemCart();
    currentDrive_ = (uint16_t)bootDrive_;
    // Terminal sobre (GUI, cf. util/Log.hpp) : une ligne quand le dossier CHANGE, pas à
    // chaque reconfiguration (le montage est refait après chaque Apply).
    static std::string lastShown;
    for (auto& d : emudrives_)
        if (d.used) {
            if (neost::log::verbose())
                neost::log::err("[gemdos] HDD GEMDOS : %c: <-> %s\n",
                                'A' + d.driveNumber, d.hdEmuDir.c_str());
            else if (d.hdEmuDir != lastShown)
                neost::log::err("[disk] %c: %s\n", 'A' + d.driveNumber, d.hdEmuDir.c_str());
            lastShown = d.hdEmuDir;
        }
    return true;
}

// Installe la cartouche système ($FA0000) : le TOS exécutera son C-INIT au boot.
// ⚠ Écrase une éventuelle cartouche utilisateur (même stockage) : on efface donc
// AUSSI son chemin, sans quoi unmount() croirait plus tard qu'une cartouche
// fichier est branchée et laisserait la cartouche système en place.
void GemdosHd::installSystemCart() {
    trace_ = neost::env::get("NEOST_GEMDOS_TRACE") != nullptr;
    bus_.cart.assign(Cart_data, Cart_data + sizeof(Cart_data));
    bus_.clearCartPath();
    bus_.gemdos = this;
    active_ = true;
}

void GemdosHd::unmount() {
    if (!active_) return;
    clearAllFileHandles();
    clearInfOverride();
    for (auto& d : emudrives_) { d.used = false; d.driveNumber = -1; d.hdEmuDir.clear(); }
    nDrives_ = 0;
    mountedDirectory_.clear();
    connectedDriveMask_ = 0;
    bootDrive_ = 0;
    currentDrive_ = 0;
    procPaths_.clear();
    extraAttr_.clear();
    content_.clear();
    journalClear();
    bus_.gemdos = nullptr;
    // Ne retirer QUE la cartouche système GEMDOS — reconnaissable à son chemin VIDE
    // (elle est posée en mémoire par setDirectory, pas chargée d'un fichier). Vider
    // inconditionnellement effaçait une cartouche UTILISATEUR fraîchement branchée,
    // les deux partageant le même stockage bus_.cart ($FA0000).
    if (bus_.mountedCartPath().empty()) bus_.ejectCart();
    active_ = false;
    neost::log::err("[gemdos] GEMDOS HDD unmounted\n");
}

void GemdosHd::reset() {
    const uint32_t previousMask = driveMask();
    // Frontière de session : aucun handle ne doit changer de lecteur en plein vol.
    // Une résolution impossible désactive les lettres, pas la configuration hôte.
    if (active_ && !mountedDirectory_.empty() && !initDrives(mountedDirectory_)) {
        // Au reset, une ancienne lettre pourrait désormais appartenir à ACSI.
        // Garder la configuration et la cartouche, mais aucune redirection périmée.
        for (auto& drive : emudrives_) drive = EmuDrive{};
        nDrives_ = 0;
        connectedDriveMask_ = 0;
        bootDrive_ = 0;
        clearAllInternalDTAs();
    }
    if (driveMask() != previousMask) {
        std::string letters;
        for (int drive = 2; drive < 26; ++drive)
            if (driveMask() & (uint32_t(1) << drive)) {
                if (!letters.empty()) letters += ", ";
                letters += char('A' + drive);
                letters += ':';
            }
        neost::log::err("[gemdos] drive mapping updated: %s\n",
                        letters.empty() ? "no available drive" : letters.c_str());
    }
    initGemdos_ = false;
    initCurPaths();
    procPaths_.clear();
    actPd_ = 0;
    currentDrive_ = (uint16_t)bootDrive_;
    clearAllFileHandles();
}

// -----------------------------------------------------------------------------
//  Accès mémoire ST (port des helpers STMemory_*)
// -----------------------------------------------------------------------------
// ⚠ NON-FAUTIVES, comme les STMemory_* d'Hatari : ces helpers tournent HORS de
// Moira::execute(), donc hors de tout try/catch — un pointeur invité forgé vers
// une MMIO fautive ($FF8604, $FF9200…) jetait moira::BusError jusqu'à
// std::terminate (crash de l'émulateur entier). Lecture : RAM + ROM ; écriture :
// RAM seule. Hors zone → 0 / écriture ignorée, l'appel GEMDOS échoue proprement
// par ses propres chemins d'erreur. Bonus : plus d'effet de bord MMIO (une
// lecture ACIA consommait l'octet RX pendant un trap).
uint8_t  GemdosHd::readByte (uint32_t a) { return checkArea(a, 1, true) ? bus_.read8(a)  : 0; }
uint16_t GemdosHd::readWord (uint32_t a) { return checkArea(a, 2, true) ? bus_.read16(a) : 0; }
uint32_t GemdosHd::readLong (uint32_t a) { return checkArea(a, 4, true) ? bus_.read32(a) : 0; }
void GemdosHd::writeByte(uint32_t a, uint8_t  v) { if (checkArea(a, 1, false)) bus_.write8(a, v); }
void GemdosHd::writeWord(uint32_t a, uint16_t v) { if (checkArea(a, 2, false)) bus_.write16(a, v); }
void GemdosHd::writeLong(uint32_t a, uint32_t v) { if (checkArea(a, 4, false)) bus_.write32(a, v); }
void GemdosHd::flushCache() {
    if (machineHas68030(bus_.machine)) cpu_.flush030Caches();
    else bus_.megaSteCacheFlushIfEnabled();
}

bool GemdosHd::checkArea(uint32_t addr, uint32_t size, bool allowRom) {
    if (size == 0) size = 1;
    if (bus_.hostRamPtr(addr, size)) return true;
    if (allowRom) {
        const uint32_t a = bus_.normalizeAddress(addr);
        const uint32_t romEnd = bus_.romBase + bus_.romWindowSize();
        if (a >= bus_.romBase && a < romEnd && size <= romEnd - a)
            return true;
        // Port cartouche, lu par le TOS comme n'importe quelle mémoire (Hatari :
        // banque ABFLAG_ROM, cpu/memory.c). Un tampon Fwrite ou un nom de fichier
        // posé là était refusé (ERANGE, ou repli sur le TOS).
        if (a >= stmap::CART_BASE && a < stmap::CART_END && size <= stmap::CART_END - a)
            return true;
    }
    return false;
}

bool GemdosHd::getString(uint32_t addr, std::string& out) {
    out.clear();
    for (int i = 0; i < 0x10000; i++) {
        if (!checkArea(addr + i, 1, /*allowRom=*/true)) return false;
        uint8_t c = readByte(addr + i);
        if (c == 0) return true;
        out.push_back((char)c);
    }
    return false;
}

// -----------------------------------------------------------------------------
//  Accès registres 68000
// -----------------------------------------------------------------------------
uint32_t GemdosHd::reg(int idx)            { return cpu_.reg(idx); }
void     GemdosHd::setDreg(int n, uint32_t v) { cpu_.setReg(n, v); }
void     GemdosHd::setAreg(int n, uint32_t v) { cpu_.setReg(8 + n, v); }
uint16_t GemdosHd::getSR()                 { return cpu_.sr(); }
void     GemdosHd::setSR(uint16_t v)       { cpu_.setSr(v); }
uint32_t GemdosHd::getUSP()                { return cpu_.usp(); }
uint32_t GemdosHd::getPC()                 { return cpu_.pc(); }

// Raccourci : pose D0 (valeur signée → 32 bits).
static inline void setD0(Cpu68k& cpu, int32_t v) { cpu.setReg(0, (uint32_t)v); }

// -----------------------------------------------------------------------------
//  Initialisation des lecteurs (port de GemDOS_InitDrives + helpers)
// -----------------------------------------------------------------------------
static bool hostDriveFolderExists(std::string& path, int drive) {
    if (neost::u8::access(path.c_str(), F_OK) != 0) {           // essaye la lettre en minuscule
        if (!path.empty()) path.back() = (char)tolower((unsigned char)path.back());
    }
    if (drive > 1 && neost::u8::access(path.c_str(), F_OK) == 0) {
        struct stat st;
        if (neost::u8::stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) return true;
    }
    return false;
}

// Détermine le nombre max de partitions (GemDOS_DetermineMaxPartitions).
static bool determineMaxPartitions(const std::string& dir, int& maxDrives) {
    maxDrives = 0;
    neost::u8::Dir d(dir);
    if (!d) {
        neost::log::err("[gemdos] cannot access: %s\n", dir.c_str());
        return false;
    }
    int last = 0;
    while (const char* name = d.next()) {
        if (!name[0] || name[0] == '.') continue;
        const char letter = (char)toupper((unsigned char)name[0]);
        // Un fichier ordinaire d'une lettre fait partie d'un lecteur simple.
        if (letter < 'C' || letter > 'Z' || name[1] || !dirExists(dir + PATHSEP + name)) {
            last = 0;
            break;
        }
        last = std::max(last, letter - 'C' + 1);
    }
    maxDrives = last ? last : 1;  // dossier vide ou ne contenant que des fichiers cachés
    return last > 0;
}

uint32_t GemdosHd::driveMask() const {
    uint32_t mask = 0;
    for (const auto& drive : emudrives_)
        if (drive.used) mask |= uint32_t(1) << drive.driveNumber;
    return mask;
}

int GemdosHd::firstMappedDrive() const {
    for (const auto& drive : emudrives_)
        if (drive.used) return drive.driveNumber;
    return -1;
}

int GemdosHd::partitionCount() const {
    return partitionCountProvider_ ? partitionCountProvider_() : 0;
}

bool GemdosHd::initDrives(const std::string& hostDir) {
    int nMaxDrives = 0;
    bool multi = determineMaxPartitions(hostDir, nMaxDrives);

    const int skipped = multi ? 0 : partitionCount();
    if (skipped < 0 || skipped >= MAX_HARDDRIVES) return false;
    EmuDrive candidate[MAX_HARDDRIVES];
    int mapped = 0;
    uint32_t mask = 0;
    for (int i = 0; i < nMaxDrives && i + skipped < MAX_HARDDRIVES; i++) {
        EmuDrive& d = candidate[i + skipped];
        d.hdEmuDir = hostDir;
        cleanFileName(d.hdEmuDir);
        if (multi) { d.hdEmuDir.push_back(PATHSEP); d.hdEmuDir.push_back((char)('C' + i)); }
        int driveNumber = 2 + i + skipped;
        if (hostDriveFolderExists(d.hdEmuDir, driveNumber)) {
            // SÉCURITÉ/correction — canonicaliser PHYSIQUEMENT la racine du lecteur au
            // montage (le dossier vient d'être confirmé existant). Sans ça, hdEmuDir
            // restait LEXICAL (makeAbsoluteName seul) alors que tout `host` produit par
            // clampToSandbox est physicalCanon() (liens résolus) : sur un montage dont
            // le chemin traverse un lien symbolique (macOS /tmp→/private/tmp, ~ ou /var
            // symlinkés sous Linux), les deux vivaient dans des espaces de noms distincts.
            // Conséquences RÉELLES : gemChDir comparait host canonique vs hdEmuDir brut
            // → Dsetpath échouait toujours en EPTHNF (« Impossible de définir le dossier »),
            // et gemSFirst("C:\\") calculait rootLen sur la longueur brute → scan du dossier
            // PARENT du bac à sable. Canonicaliser ici met TOUTES les comparaisons
            // host↔hdEmuDir (gemChDir, gemSFirst, gemDgetpath, createHostFileName) dans le
            // même espace de noms. Idempotent (physicalCanon(canon) == canon).
            d.hdEmuDir = physicalCanon(d.hdEmuDir);
            d.driveNumber = driveNumber;
            d.used = true;
            mask |= (1u << driveNumber);
            mapped++;
        } else {
            d.used = false;
        }
    }
    if (!mapped) return false;
    // Valider toute la table avant de fermer les fichiers du montage précédent.
    clearAllFileHandles();
    clearAllInternalDTAs();
    for (int i = 0; i < MAX_HARDDRIVES; ++i) emudrives_[i] = std::move(candidate[i]);
    nDrives_ = mapped;
    partitioned_ = multi;
    connectedDriveMask_ = mask;
    initCurPaths();
    // Lecteur de boot : C: si présent, sinon A:. (Affiné par _bootdev au boot.)
    bootDrive_ = 0;
    if (emudrives_[0].used) bootDrive_ = 2;
    return true;
}

void GemdosHd::initCurPaths() {
    for (auto& d : emudrives_) {
        if (d.used) { d.fsCurrPath = d.hdEmuDir; addSlash(d.fsCurrPath); }
    }
}

// -----------------------------------------------------------------------------
//  Gestion des handles de fichiers
// -----------------------------------------------------------------------------
int GemdosHd::backingHandle(int i) const {
    const int owner = fileHandles_[i].aliasOf;
    return owner < 0 ? i : owner;
}

int GemdosHd::closeFileHandle(int i, bool guestClose) {
    FileHandle& fh = fileHandles_[i];
    if (!fh.used) return GEMDOS_EOK;
    if (fh.aliasOf >= 0) {
        fh = {};
        return GEMDOS_EOK;
    }
    // Un autre numéro désigne encore ce fichier ouvert. Transférer l'OFD
    // garde le même curseur, y compris si le premier numéro est réutilisé.
    for (int j = 0; j < MAX_FILE_HANDLES; ++j) {
        auto& alias = fileHandles_[j];
        if (alias.aliasOf != i) continue;
        const uint32_t owner = alias.basepage;
        alias = std::move(fh);
        alias.basepage = owner;
        fh = {};
        for (auto& other : fileHandles_)
            if (other.aliasOf == i) other.aliasOf = j;
        replaceForcedTarget(i, j);
        return GEMDOS_EOK;
    }
    replaceForcedTarget(i, -1);
    if (guestClose && fh.fp && fh.fp == infFile_) {
        // Le bureau EmuTOS ouvre deux fois cet INF : seule sa dernière fermeture
        // réelle invalide les autres ouvertures du même fichier virtuel.
        FILE* inf = infFile_;
        closeInfOverride(inf);
        if (!infFile_) forgetInfHandles(inf);
        fh = {};
        return GEMDOS_EOK;
    }
    // L'INF virtuel appartient à l'override (fermé par closeInfOverride).
    const bool real = fh.used && fh.fp && fh.fp != infFile_;
    const GemdosContent::GuestEdit edit(content_, fh.actualName);   // attributs et date, plus bas
    const int result = real && fclose(fh.fp) != 0 ? errno2gemdos(errno, false) : GEMDOS_EOK;
    if (real && !fh.actualName.empty()) {
        if (fh.written || (fh.datimeSet && !hostTime_ && !writeProtect_)) journalTouch(fh.actualName);
        // Fermeture d'un fichier modifié : le TOS pose le bit archive et recopie dans
        // l'entrée de dossier la date de l'OFD — celle d'un Fdatime, s'il y en a eu un,
        // qu'un Fwrite postérieur n'efface pas. [C] EmuTOS fsopnclo.c:530-545 @ 5679730f ;
        // TOS 1.04, 2.06 et EmuTOS exécutés (banc A/B, Fdatime avant et après Fwrite).
        if (fh.written) setExtraAttr(fh.actualName, extraAttrOf(fh.actualName) | FA_ARCHIVE);
        if (fh.datimeSet && !hostTime_ && !writeProtect_) {
            struct stat st;
            if (neost::u8::stat(fh.actualName.c_str(), &st) == 0) {
                struct utimbuf tb;
                tb.actime = st.st_atime;
                tb.modtime = tos2Time(fh.datime[0], fh.datime[1]);
                neost::u8::utime(fh.actualName.c_str(), &tb);
            }
        }
    }
    fh.fp = nullptr;
    fh.basepage = 0;
    fh.used = false;
    fh.datimeSet = false;
    fh.written = false;
    fh.deleted = false;
    return result;
}

// Le fichier hôte `host` va être détruit (Fdelete, Fcreate qui le remplace). [C] EmuTOS
// fsopnclo.c ixdel @ 5679730f : ouvert par un AUTRE processus → EACCDN, rien n'est
// détruit ; ouvert par le processus courant → son OFD est fermé (ixclose) et l'entrée
// de handle reste, marquée, jusqu'au Fclose qui rendra EINTRN. TOS 1.04, 1.62, 2.06
// et EmuTOS exécutés (banc A/B). openByOther vérifie (rien ne change), markDeleted délie :
// séparés pour ne délier qu'une fois la destruction RÉUSSIE (un fopen ou un unlink qui
// échoue laissait les handles du processus marqués détruits sur un fichier intact).
bool GemdosHd::openByOther(const std::string& host) {
    const uint32_t current = currentBasepage();
    for (int i = 0; i < MAX_FILE_HANDLES; ++i) {
        const auto& slot = fileHandles_[i];
        const auto& fh = fileHandles_[backingHandle(i)];
        if (slot.used && slot.basepage != current && !fh.deleted && fh.fp && fh.fp != infFile_
            && fh.actualName == host) return true;
    }
    return false;
}
void GemdosHd::markDeleted(const std::string& host) {
    for (auto& fh : fileHandles_) {
        if (!fh.used || fh.deleted || !fh.fp || fh.fp == infFile_ || fh.actualName != host) continue;
        fclose(fh.fp);                 // Windows ne détruit pas un fichier encore ouvert
        fh.fp = nullptr;
        fh.deleted = true;
        fh.datimeSet = false;
        fh.written = false;
    }
}

// Heure GEMDOS de la machine émulée, en time_t hôte (heure locale, comme les dates des
// fichiers hôtes) : celle que le GEMDOS de la ROM aurait posée sur l'entrée créée, lue
// dans ses propres variables (romGemdosClock). Faute de les trouver (ROM inconnue) :
// la puce d'horloge, que Machine lit (IKBD, RTC d'un Mega) — approchée, cf. plus bas.
// Banc : tools/run_gemdos_clock.py (même run, même programme : C: hôte contre A:
// disquette, où le GEMDOS de la ROM écrit l'entrée FAT).
bool GemdosHd::emulatedNow(time_t& t) {
    uint16_t tw = 0, dw = 0;
    if (!romGemdosClock(tw, dw) && (!clockProvider_ || !clockProvider_(tw, dw))) return false;
    t = tos2Time(tw, dw);
    return t != (time_t)-1;
}

// Date et heure (format DOS) que tient le GEMDOS de la ROM, dans deux mots de son BSS.
// Ce GEMDOS ne relit PAS la puce d'horloge à chaque appel : il ensemence ses mots au
// boot, les avance lui-même au tic (2 000 ms par pas de 2 s) et son Fcreate (ixcreat)
// les recopie dans l'entrée de répertoire. Les lire rend donc exactement ce qu'il
// écrirait — date de la ROM quand l'horloge n'a pas répondu au boot, année convertie à
// sa façon, retard de son propre compte sur la puce, Tsetdate/Tsettime de l'invité —
// sans modèle par version. [C] Désassemblage, TOS 1.04 US :
//   · Tgetdate $FCA1A6 `link a6,#-4 ; clr.l d0 ; move.w $60BE.l,d0 ; unlk ; rts`,
//     Tgettime $FCA234 (même forme, $378A), entrées $2A et $2C de la table des
//     fonctions GEMDOS ($FE856A, 6 octets par entrée : routine, nombre de mots) ;
//   · Tsetdate $FCA21A / Tsettime $FCA27E écrivent ces mots, puis XBIOS Settime ;
//   · tic $FC9EAE : +1 au mot d'heure toutes les 2 000 ms, report sur la date ;
//   · boot $FC0438 : date = os_gendat ($FC001E), puis RTC du Mega ($FC1F4C) ou, à
//     défaut, Gettime IKBD ($FC31A8) si le jour rendu est non nul ;
//   · ixcreat $FC6F62/$FC6F78 : heure → ($16,a4), date → ($18,a4) de l'entrée.
// Formes relevées (toutes les ROM disponibles ; mots identiques d'un pays à l'autre) :
//   TOS 1.00/1.02  link ; move.w $v.l,d0 ; ext.l d0 ; unlk ; rts
//                  1.00 $609E/$4E0E, 1.02 (et Mega TOS 1.02) $8840/$75B0 ;
//   TOS 1.04–3.06  link ; clr.l d0 ; move.w $v.l,d0 ; unlk ; rts — 1.04 $60BE/$378A,
//                  1.06 et 1.62 $60FE/$37CA, 2.05 $6618/$3BB8, 2.06 $686C/$3DEC ;
//   EmuTOS         moveq #0,d0 ; move.w $v.l,d0 ; rts (même table de 6 octets) —
//                  etos192 du 2025-06-07 $6AA0/$6AA2, etos256 $74B0/$74B2.
// Les adresses changent d'une construction à l'autre : on les retrouve ici dans la ROM
// chargée — deux routines de cette forme dont les adresses figurent dans la ROM à
// 12 octets d'écart (entrées $2A puis $2C de la table), sans table par version.
// [F] TOS 4.02 et 4.04, où aucune de ces formes n'existe, et toute ROM où la recherche échoue : la puce d'horloge,
// qui peut avancer de 2 s sur le compte du GEMDOS (EmuTOS 192 Ko sur ST : 12:00:06
// contre 12:00:04) et ignore le report d'une date de ROM. Tranché par : la routine
// de cette ROM, ajoutée aux formes ci-dessus.
bool GemdosHd::romGemdosClock(uint16_t& tw, uint16_t& dw) {
    const std::vector<uint8_t>& rom = bus_.rom;
    const size_t n = rom.size();
    struct Getter { uint32_t entry; uint32_t var; };
    std::vector<Getter> getters;
    // move.w $abs.l,d0 (30 39 xx xx xx xx), encadré d'une des trois formes.
    auto is = [&](size_t at, std::initializer_list<int> bytes) {
        if (at + bytes.size() > n) return false;
        size_t i = at;
        for (int b : bytes) { if (b >= 0 && rom[i] != uint8_t(b)) return false; ++i; }
        return true;
    };
    for (size_t i = 0; i + 6 <= n; i += 2) {             // l'opcode ET son adresse absolue
        if (rom[i] != 0x30 || rom[i + 1] != 0x39) continue;
        const uint32_t var = uint32_t(rom[i + 2] << 24 | rom[i + 3] << 16 | rom[i + 4] << 8 | rom[i + 5]);
        size_t start = n;
        if (i >= 4 && is(i - 4, {0x4E, 0x56, 0xFF, 0xFC}) && is(i + 6, {0x48, 0xC0, 0x4E, 0x5E, 0x4E, 0x75}))
            start = i - 4;                                   // TOS 1.00/1.02
        else if (i >= 6 && is(i - 6, {0x4E, 0x56, 0xFF, 0xFC, 0x42, 0x80}) && is(i + 6, {0x4E, 0x5E, 0x4E, 0x75}))
            start = i - 6;                                   // TOS 1.04 à 3.06
        else if (i >= 2 && is(i - 2, {0x70, 0x00}) && is(i + 6, {0x4E, 0x75}))
            start = i - 2;                                   // EmuTOS
        if (start < n) getters.push_back({bus_.romBase + uint32_t(start), var});
    }
    auto refAt = [&](uint32_t ptr) {                         // offsets où l'adresse figure
        std::vector<size_t> at;
        const uint8_t b[4] = {uint8_t(ptr >> 24), uint8_t(ptr >> 16), uint8_t(ptr >> 8), uint8_t(ptr)};
        for (auto it = rom.begin(); (it = std::search(it, rom.end(), b, b + 4)) != rom.end(); ++it)
            at.push_back(size_t(it - rom.begin()));
        return at;
    };
    for (const Getter& date : getters) {
        for (size_t at : refAt(date.entry)) {
            if (at + 22 > n) continue;
            auto ptr = [&](size_t o) {
                return uint32_t(rom[o] << 24 | rom[o + 1] << 16 | rom[o + 2] << 8 | rom[o + 3]);
            };
            // Tsetdate ($2B, +6) et Tsettime ($2D, +18) : des routines de la ROM, eux aussi.
            auto inRom = [&](uint32_t p) { return p >= bus_.romBase && p - bus_.romBase < n; };
            if (!inRom(ptr(at + 6)) || !inRom(ptr(at + 18))) continue;
            const uint32_t next = ptr(at + 12);
            for (const Getter& time : getters) {
                if (time.entry != next || time.var == date.var) continue;
                dw = bus_.peek16(date.var);
                tw = bus_.peek16(time.var);
                return true;
            }
        }
    }
    return false;
}

void GemdosHd::unforceFileHandle(int i) { forced_[i].handle = -1; forced_[i].basepage = 0; }
void GemdosHd::clearAllFileHandles() {
    for (int i = 0; i < MAX_FILE_HANDLES; i++) closeFileHandle(i);
    for (int i = 0; i < FORCED_HANDLES; i++) unforceFileHandle(i);
}
int GemdosHd::findFreeFileHandle() {
    for (int i = 0; i < MAX_FILE_HANDLES; i++) if (!fileHandles_[i].used) return i;
    return -1;
}

void GemdosHd::clearInternalDTA(int idx) {
    dtas_[idx].found.clear();
    dtas_[idx].atari.clear();
    dtas_[idx].used = false;
}
void GemdosHd::clearAllInternalDTAs() {
    if (dtas_.empty()) dtas_.resize(DTA_CACHE_INC);
    for (size_t i = 0; i < dtas_.size(); i++) clearInternalDTA((int)i);
    dtaIndex_ = 0;
}

// -----------------------------------------------------------------------------
//  Lecteur, dossiers courants et handles standard par processus (cf. ProcPaths)
// -----------------------------------------------------------------------------
namespace {
constexpr uint32_t BP_PARENT = 0x24, BP_TBASE = 0x08, BP_CURDRV = 0x37;  // [C] bdosdefs.h
constexpr int MAX_PARENTS = 12;   // profondeur de Pexec imbriqués suivie (borne d'Hatari)
}

// EmuTOS ne suit pas toujours les codes d'erreur d'Atari : le GEMDOS hôte remplace
// celui de la ROM pour ses lecteurs, il doit donc parler comme ELLE.
bool GemdosHd::romIsEmuTos() {
    return readLong(bus_.romBase + 0x2C) == 0x45544F53u;   // "ETOS" (en-tête de la ROM)
}

uint32_t GemdosHd::currentBasepage() {
    return actPd_ && checkArea(actPd_, 4, true) ? readLong(actPd_) : 0;
}

GemdosHd::ProcPaths* GemdosHd::procEntry(uint32_t bp) {
    for (size_t i = 0; i < procPaths_.size(); ++i) {
        if (procPaths_[i].first != bp) continue;
        ProcPaths& e = procPaths_[i].second;
        // Basepage réutilisée par un autre processus sans que son Pterm soit passé par
        // ici (terminaison interne du TOS, Mfree d'un Pexec 3 jamais lancé) : on oublie.
        // Un enfant de Pexec 3/5/7 naît avec p_parent et parfois p_tbase à zéro : le TOS
        // ne les pose qu'au chargement et au lancement ([C] EmuTOS proc.c init_pd_fields,
        // proc_go @ 5679730f). Un champ encore nul à la création est adopté, pas comparé.
        if (checkArea(bp, 0x100, false)) {
            if (!e.parent) e.parent = readLong(bp + BP_PARENT);
            if (!e.tbase)  e.tbase  = readLong(bp + BP_TBASE);
        }
        if (!checkArea(bp, 0x100, false) || readLong(bp + BP_PARENT) != e.parent
            || readLong(bp + BP_TBASE) != e.tbase) {
            procPaths_.erase(procPaths_.begin() + (long)i);
            return nullptr;
        }
        return &e;
    }
    return nullptr;
}

GemdosHd::ProcPaths* GemdosHd::chainEntry(uint32_t bp) {
    for (int depth = 0; bp && depth < MAX_PARENTS && checkArea(bp, 0x100, false); ++depth) {
        if (ProcPaths* e = procEntry(bp)) return e;
        const uint32_t parent = readLong(bp + BP_PARENT);
        if (parent == bp) break;
        bp = parent;
    }
    return nullptr;
}

GemdosHd::ProcPaths GemdosHd::effectiveState(uint32_t bp) {
    if (ProcPaths* e = chainEntry(bp)) return *e;
    ProcPaths root;                                   // chemins vides = fsCurrPath
    for (int i = 0; i < FORCED_HANDLES; ++i) root.forced[i] = forced_[i].handle;
    return root;
}

GemdosHd::ProcPaths* GemdosHd::ensureEntry(uint32_t bp, uint32_t creator) {
    if (!bp || !checkArea(bp, 0x100, false)) return nullptr;
    if (ProcPaths* e = procEntry(bp)) return e;
    // Instantané de ce que le parent voit À CET INSTANT ([C] proc.c init_pd_files).
    // `creator` : le parent connu de l'appelant, pour un enfant pas encore lancé dont
    // p_parent vaut encore zéro.
    const uint32_t parent = readLong(bp + BP_PARENT);
    const uint32_t from = parent ? parent : creator;
    ProcPaths fresh = effectiveState(from != bp ? from : 0);
    for (int i = 0; i < MAX_HARDDRIVES; ++i)
        if (emudrives_[i].used && fresh.path[i].empty()) fresh.path[i] = emudrives_[i].fsCurrPath;
    fresh.parent = parent;
    fresh.tbase  = readLong(bp + BP_TBASE);
    fresh.ran    = false;                             // instantané du parent : pas son état de vie
    // Borne : une entrée par processus vivant ; au-delà de 64, la plus ancienne est
    // forcément périmée (le TOS n'imbrique pas autant de Pexec).
    if (procPaths_.size() >= 64) procPaths_.erase(procPaths_.begin());
    procPaths_.emplace_back(bp, std::move(fresh));
    return &procPaths_.back().second;
}

// Enfants créés par le TOS (Pexec 3/5/7 d'un programme hors lecteur hôte) et pas encore
// lancés : leur basepage a déjà recopié l'état du parent côté TOS. Avant que le parent
// ne change le sien côté NeoST, on leur donne la même photographie, sans quoi un
// Pexec 4 ultérieur leur montrerait l'état NOUVEAU du parent (chaîne paresseuse).
// On les trouve par les descripteurs mémoire du GEMDOS (cf. giveBlockToChild) : bloc
// possédé par le parent, commençant par une basepage dont p_lowtpa est elle-même et
// p_parent le parent, ou zéro tant que l'enfant n'est pas lancé. Les enfants chargés
// par NeoST ont déjà leur entrée.
void GemdosHd::freezeChildren(uint32_t bp) {
    if (!bp) return;
    const uint32_t membot = readLong(0x432);
    const uint32_t ramTop = (uint32_t)bus_.ram.size();
    if (membot <= 0x800 || membot > ramTop) return;
    for (uint32_t a = 0x800; a + 16 <= membot; a += 2) {
        if (readLong(a + 12) != bp) continue;                     // m_own
        const uint32_t start = readLong(a + 4), len = readLong(a + 8);
        if (start == bp || (start & 1) || len < 0x100 || len > ramTop || start + len > ramTop) continue;
        const uint32_t parent = readLong(start + BP_PARENT);
        if (readLong(start) != start || (parent != bp && parent != 0)) continue;
        const uint32_t hitpa = readLong(start + 4);
        if (hitpa <= start || hitpa > ramTop) continue;
        ensureEntry(start, bp);
    }
}

const std::string& GemdosHd::currentPath(int drive) {
    if (ProcPaths* e = chainEntry(currentBasepage()))
        if (!e->path[drive - 2].empty()) return e->path[drive - 2];
    return emudrives_[drive - 2].fsCurrPath;
}

void GemdosHd::setCurrentPath(int drive, const std::string& host) {
    const uint32_t bp = currentBasepage();
    freezeChildren(bp);
    if (ProcPaths* e = ensureEntry(bp)) e->path[drive - 2] = host;
    else emudrives_[drive - 2].fsCurrPath = host;
}

int GemdosHd::forcedHandle(int stdh) {
    if (stdh < 0 || stdh >= FORCED_HANDLES) return -1;
    const int idx = effectiveState(currentBasepage()).forced[stdh];
    return idx >= 0 && idx < MAX_FILE_HANDLES && fileHandles_[idx].used ? idx : -1;
}

void GemdosHd::setForcedHandle(int stdh, int idx) {
    if (stdh < 0 || stdh >= FORCED_HANDLES) return;
    const uint32_t bp = currentBasepage();
    freezeChildren(bp);
    if (ProcPaths* e = ensureEntry(bp)) e->forced[stdh] = idx;
    else forced_[stdh].handle = idx;
}

void GemdosHd::replaceForcedTarget(int idx, int replacement) {
    for (auto& f : forced_) if (f.handle == idx) f.handle = replacement;
    for (auto& pe : procPaths_)
        for (int& f : pe.second.forced) if (f == idx) f = replacement;
}

int GemdosHd::currentDrive() {
    // [C] EmuTOS fsmain.c xsetdrv @ 5679730f : Dsetdrv écrit run->p_curdrv ; Pexec le
    // recopie du parent (proc.c). Lire la basepage suit donc le vrai lecteur courant
    // de CE processus — un enfant qui change de lecteur ne le change plus pour son
    // parent. Repli sur le dernier Dsetdrv vu tant que la basepage est illisible (boot).
    // [C] TOS 4.02 et 4.04 exécutés (2026-12-04, programme lancé par le bureau depuis C:
    // qui lit son octet $37 puis appelle Dgetdrv, avant et après un Dsetdrv(2)) : Dgetdrv
    // rend 2 mais l'octet $37 de la basepage reste à 0 ; TOS 1.04, 1.62, 2.06 et EmuTOS y
    // ont 2. Sous TOS 4, l'octet n'est donc pas le lecteur courant : on suit le dernier
    // Dsetdrv, comme [D] Hatari gemdos.c:1649 @ 36a8acf0 (GemDOS_SetDrv, CurrentDrive global).
    // Sans cela, un programme lancé de C: qui ouvre « DATA.BIN » sans lecteur voyait sa
    // requête partir vers A: (EKO System, Electric Night : EPTHNF, retour au bureau).
    if (bus_.tosVersion >= 0x400 && !romIsEmuTos()) return currentDrive_;
    const uint32_t bp = currentBasepage();
    if (bp && checkArea(bp + BP_CURDRV, 1, false)) {
        const uint8_t drv = readByte(bp + BP_CURDRV);
        if (drv < 26) return drv;
    }
    return currentDrive_;
}

void GemdosHd::forgetProcess(uint32_t bp) {
    for (size_t i = 0; i < procPaths_.size(); ++i)
        if (procPaths_[i].first == bp) { procPaths_.erase(procPaths_.begin() + (long)i); break; }
}

// Processus morts sans que la cartouche ait vu leur Pterm. [C] EmuTOS bdos/console.c:101,
// 224, 405 et proc.c:604 @ 5679730f : Ctrl-C à la console appelle xterm(-32) DANS le
// GEMDOS, sans trap #1 ; xterm → ixterm ferme les fichiers du processus, rend ses
// dossiers courants et sa mémoire. Le trap seul (terminateClose) ne le voyait pas : le
// processus suivant né à la même basepage héritait du dossier, des Fforce et des fichiers
// hôtes ouverts du mort, et son parent ne pouvait plus détruire ces fichiers (EACCDN).
// TOS 1.04 et EmuTOS exécutés, programmes sur A: et fichiers sur A: puis C:.
//
// Règle retenue : le TOS n'a qu'UN processus courant, et ses ancêtres (p_parent) sont
// les seuls autres vivants qui puissent avoir agi — Pexec 0/4/6 est synchrone, un
// accessoire travaille au nom de l'application courante (ses fichiers lui appartiennent),
// Ptermres ferme les fichiers du résident. Un propriétaire hors de cette chaîne qu'on a
// vu marcher est donc mort. Appelée à CHAQUE appel GEMDOS : le parent d'un tué en fait
// toujours au moins un (le Pexec suivant) avant qu'une autre naissance réutilise la
// basepage. Écartées, et pourquoi :
//  · purger à la naissance seulement (pexecBpCreated) : ne voit pas un enfant chargé par
//    le TOS depuis A:, ni un fichier du mort que le parent détruit avant tout Pexec ;
//  · chaîner etv_term ($408) : demande du code 68000 de plus dans la cartouche, et un
//    programme qui pose son propre etv_term sans chaîner le court-circuite.
// Enfant de Pexec 3/5 pas encore lancé : hors chaîne mais jamais vu marcher, gardé.
// Chaîne non terminée (p_parent bouclé au-delà de 64, basepage illisible) : rien.
void GemdosHd::reapDead() {
    const uint32_t current = currentBasepage();
    if (!current || !checkArea(current, 0x100, false)) return;
    constexpr int kMaxChain = 64;
    uint32_t chain[kMaxChain];
    int n = 0;
    bool rooted = false;
    for (uint32_t bp = current; n < kMaxChain;) {
        chain[n++] = bp;
        const uint32_t parent = readLong(bp + BP_PARENT);
        // Racine : pas de parent, lui-même, ou hors RAM (la basepage du processus de boot).
        if (!parent || parent == bp || !checkArea(parent, 0x100, false)
            || std::find(chain, chain + n, parent) != chain + n) { rooted = true; break; }
        bp = parent;
    }
    if (!rooted) return;
    auto alive = [&](uint32_t bp) { return std::find(chain, chain + n, bp) != chain + n; };
    for (int i = 0; i < MAX_FILE_HANDLES; ++i) {
        const FileHandle& fh = fileHandles_[i];
        // basepage nulle : ouvert au boot, sans processus lisible. L'INF virtuel appartient
        // à l'override (fermé par closeInfOverride).
        if (!fh.used || !fh.basepage || alive(fh.basepage) || (infFile_ && fileHandles_[backingHandle(i)].fp == infFile_)) continue;
        if (trace_) neost::log::err("[gemdos] process $%06X ended without Pterm: closing handle %d\n",
                                    fh.basepage, i + BASE_FILEHANDLE);
        closeFileHandle(i);
    }
    for (size_t i = 0; i < procPaths_.size();) {
        auto& pe = procPaths_[i];
        if (alive(pe.first)) { pe.second.ran = true; ++i; continue; }
        if (pe.second.ran) {
            if (trace_) neost::log::err("[gemdos] process $%06X ended without Pterm: state forgotten\n", pe.first);
            procPaths_.erase(procPaths_.begin() + (long)i);
            continue;
        }
        ++i;
    }
}

// -----------------------------------------------------------------------------
//  Attributs caché/système/archive (cf. extraAttr_ dans le .hpp)
// -----------------------------------------------------------------------------
// Stockage hôte des trois bits. Windows a les mêmes trois attributs que FAT ; macOS,
// Linux et Android gardent un octet dans l'attribut étendu « user.neost.tosattr »
// (aucun fichier annexe, `cp -p`, `rsync -X` et les archives qui le savent le
// transportent). Sans support (web, FAT ou partage sans xattr), rien n'est écrit et la
// table de session reste seule. Lecture : true si l'hôte a répondu (bits, ou 0 en
// l'absence d'attribut).
namespace {
constexpr uint8_t TOS_EXTRA_BITS = FA_HIDDEN | FA_SYSTEM | FA_ARCHIVE;
#if defined(_WIN32)
bool hostAttrRead(const std::string& host, uint8_t& bits) {
    const DWORD a = GetFileAttributesW(std::filesystem::path(host).wstring().c_str());
    if (a == INVALID_FILE_ATTRIBUTES) return false;
    bits = uint8_t(((a & FILE_ATTRIBUTE_HIDDEN)  ? FA_HIDDEN  : 0)
                 | ((a & FILE_ATTRIBUTE_SYSTEM)  ? FA_SYSTEM  : 0)
                 | ((a & FILE_ATTRIBUTE_ARCHIVE) ? FA_ARCHIVE : 0));
    return true;
}
bool hostAttrWrite(const std::string& host, uint8_t bits) {
    const std::wstring w = std::filesystem::path(host).wstring();
    DWORD a = GetFileAttributesW(w.c_str());
    if (a == INVALID_FILE_ATTRIBUTES) return false;
    a &= ~DWORD(FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_ARCHIVE
                | FILE_ATTRIBUTE_NORMAL);
    if (bits & FA_HIDDEN)  a |= FILE_ATTRIBUTE_HIDDEN;
    if (bits & FA_SYSTEM)  a |= FILE_ATTRIBUTE_SYSTEM;
    if (bits & FA_ARCHIVE) a |= FILE_ATTRIBUTE_ARCHIVE;
    if (!a) a = FILE_ATTRIBUTE_NORMAL;            // lecture seule gardée telle quelle
    return SetFileAttributesW(w.c_str(), a) != 0;
}
#elif defined(GEMDOS_HOST_XATTR)
constexpr char TOS_XATTR[] = "user.neost.tosattr";
bool hostAttrRead(const std::string& host, uint8_t& bits) {
    uint8_t v = 0;
#if defined(__APPLE__)
    const ssize_t n = getxattr(host.c_str(), TOS_XATTR, &v, 1, 0, 0);
    const bool absent = n < 0 && errno == ENOATTR;
#else
    const ssize_t n = getxattr(host.c_str(), TOS_XATTR, &v, 1);
    const bool absent = n < 0 && errno == ENODATA;
#endif
    bits = n == 1 ? uint8_t(v & TOS_EXTRA_BITS) : 0;
    return n == 1 || absent;
}
bool hostAttrWrite(const std::string& host, uint8_t bits) {
#if defined(__APPLE__)
    if (!bits) return removexattr(host.c_str(), TOS_XATTR, 0) == 0 || errno == ENOATTR;
    return setxattr(host.c_str(), TOS_XATTR, &bits, 1, 0, 0) == 0;
#else
    if (!bits) return removexattr(host.c_str(), TOS_XATTR) == 0 || errno == ENODATA;
    return setxattr(host.c_str(), TOS_XATTR, &bits, 1, 0) == 0;
#endif
}
#else
bool hostAttrRead(const std::string&, uint8_t&) { return false; }
bool hostAttrWrite(const std::string&, uint8_t) { return false; }
#endif
}  // namespace

uint8_t GemdosHd::extraAttrOf(const std::string& host) const {
    const auto it = extraAttr_.find(host);
    if (it != extraAttr_.end()) return it->second;
    uint8_t bits = 0;
    return hostAttrRead(host, bits) ? bits : 0;
}
void GemdosHd::setExtraAttr(const std::string& host, uint8_t bits) {
    bits &= TOS_EXTRA_BITS;
    // Lecteur protégé (--gemdos-ro) : rien n'est écrit sur l'hôte, la session suffit.
    if (!writeProtect_) hostAttrWrite(host, bits);
    if (bits) extraAttr_[host] = bits;
    else extraAttr_.erase(host);
}
// Frename réussi. `bits` : attributs de la SOURCE, lus AVANT rename() — après, le chemin
// source n'existe plus, la lecture hôte rendait 0 et l'ancien moveExtraAttr effaçait
// l'attribut étendu que le fichier venait d'emporter. Les handles ouverts suivent aussi :
// le TOS garde dans l'OFD la position de l'entrée de dossier, que Frename renomme sur
// place, et la fermeture pose archive et date Fdatime sur le NOUVEAU nom ([C] EmuTOS
// fsopnclo.c ixclose @ 5679730f ; TOS 1.04, 2.06 et EmuTOS exécutés, banc A/B). Un
// dossier renommé emporte les chemins de tout ce qu'il contient.
void GemdosHd::renameHostEntry(const std::string& from, const std::string& to, uint8_t bits, bool isDir) {
    const std::string fromDir = from + PATHSEP;
    auto movePath = [&](std::string& path) {
        if (path == from || (isDir && path.compare(0, fromDir.size(), fromDir) == 0))
            path.replace(0, from.size(), to);
    };
    for (auto& fh : fileHandles_)
        if (fh.used) movePath(fh.actualName);
    if (isDir) {
        // [C] TOS 1.04 sur disquette : Dgetpath et Fopen relatif suivent
        // le renommage d'un ancêtre du dossier courant.
        for (auto& drive : emudrives_) movePath(drive.fsCurrPath);
        for (auto& proc : procPaths_)
            for (auto& path : proc.second.path) movePath(path);
        for (auto& dta : dtas_)
            if (dta.used) movePath(dta.path);
    }
    decltype(extraAttr_) keep;
    const std::string toDir = to + PATHSEP;
    for (const auto& at : extraAttr_) {
        // La destination n'existait pas avant le renommage : toute ancienne
        // entrée sous ce nom était périmée, y compris celles de ses descendants.
        if (at.first == to || (isDir && at.first.compare(0, toDir.size(), toDir) == 0)) continue;
        std::string path = at.first;
        movePath(path);
        keep.emplace(std::move(path), at.second);
    }
    extraAttr_ = std::move(keep);
    if (!isDir) {
        // Rien de neuf à écrire sur l'hôte (l'attribut étendu suit l'inode) : on ne
        // fait que garder la session, et la retranscrire où l'hôte ne sait pas les garder.
        if (bits) setExtraAttr(to, bits);
        else extraAttr_.erase(to);
    }
}

// -----------------------------------------------------------------------------
//  Journal des écritures sur l'hôte (cf. le .hpp, setHostJournal)
// -----------------------------------------------------------------------------
namespace {
// Points uniques pour tout le processus : un point d'une autre Machine (contenu rechargé,
// redémarrage automatique) n'est jamais trouvé dans ce journal.
std::atomic<uint64_t> g_journalMarks{0};
}

void GemdosHd::journalClear() {
    journalFresh_.clear();
    journalKeepEpisode_.clear();
    journal_.clear();
    journalUndone_.clear();
    journalPending_ = 0;
    journalBytes_ = 0;
}

void GemdosHd::setHostJournal(bool on) {
    if (!on) journalClear();
    journalOn_ = on;
}

uint64_t GemdosHd::hostJournalMark() {
    if (!journalOn_ || !active_) return 0;
    hostJournalSettle(true);
    JournalInterval next;
    next.mark = ++g_journalMarks;
    journal_.push_back(std::move(next));
    journalTrim();
    return journal_.back().mark;
}

void GemdosHd::journalTrim() {
    while (journal_.size() > 1 && (journal_.size() > kJournalIntervalsMax || journalBytes_ > kJournalBytesMax)) {
        journalBytes_ -= journal_.front().bytes;
        journal_.pop_front();
    }
    auto& cur = journal_.back();
    if (journalBytes_ > kJournalBytesMax && !cur.broken) {
        // L'intervalle courant à lui seul dépasse la borne : il ne se défera pas.
        journalBytes_ -= cur.bytes;
        cur.bytes = 0;
        cur.entries.clear();
        cur.touched.clear();
        cur.broken = true;
    }
}

// L'état de `host` avant sa première modification de l'intervalle courant.
void GemdosHd::journalTouch(const std::string& host) {
    if (!journalOn_ || journalApplying_ || journal_.empty() || writeProtect_) return;
    if (!journalRewinding_) journalFresh_.insert(host);
    JournalInterval& cur = journal_.back();
    if (cur.broken || !cur.touched.insert(host).second) return;
    namespace fs = std::filesystem;
    const fs::path at = neost::u8::path(host);
    std::error_code ec;
    const fs::file_status st = fs::symlink_status(at, ec);
    JournalEntry e;
    e.path = host;
    e.existed = !ec && fs::exists(st);
    if (e.existed) {
        // Un lien symbolique, un fichier spécial ou trop gros : l'intervalle ne se défera pas.
        if (!fs::is_directory(st) && !fs::is_regular_file(st)) { cur.broken = true; return; }
        e.dir = fs::is_directory(st);
        e.perms = st.permissions();
        e.mtime = fs::last_write_time(at, ec);
        if (ec) { cur.broken = true; return; }
        e.extra = extraAttrOf(host);
        if (!e.dir) {
            const auto size = fs::file_size(at, ec);
            if (ec || size > kJournalFileMax) { cur.broken = true; return; }
            e.data.resize(std::size_t(size));
            FILE* f = neost::u8::fopenShared(host.c_str(), "rb");
            const bool read = f && std::fread(e.data.data(), 1, e.data.size(), f) == e.data.size();
            if (f) std::fclose(f);
            if (!read) { cur.broken = true; return; }
        }
    }
    const std::size_t bytes = e.data.size() + e.path.size() + sizeof(JournalEntry);
    cur.bytes += bytes;
    journalBytes_ += bytes;
    cur.entries.push_back(std::move(e));
    journalTrim();
}

// Renommage réussi de `from` en `to` : défait en renommant à rebours. Les chemins
// touchés ensuite sous l'un ou l'autre nom sont retenus de nouveau (ils ont changé d'objet).
void GemdosHd::journalRename(const std::string& from, const std::string& to) {
    if (!journalOn_ || journalApplying_ || journal_.empty() || writeProtect_) return;
    if (!journalRewinding_ && journalFresh_.erase(from)) journalFresh_.insert(to);
    JournalInterval& cur = journal_.back();
    if (cur.broken) return;
    JournalEntry e;
    e.path = from;
    e.to = to;
    const std::size_t bytes = from.size() + to.size() + sizeof(JournalEntry);
    cur.bytes += bytes;
    journalBytes_ += bytes;
    cur.entries.push_back(std::move(e));
    cur.touched.clear();
    journalTrim();
}

// Remet un chemin dans l'état retenu (ou défait un renommage). Passe elle-même par le
// journal : l'intervalle courant (celui du rétablissement) retient l'instant d'avant.
bool GemdosHd::journalRestore(const JournalEntry& e) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!e.to.empty()) {
        const ParentDirTime keepOld(e.path, !hostTime_), keepNew(e.to, !hostTime_);
        struct stat st {};
        const bool isDir = neost::u8::stat(e.to.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
        const uint8_t bits = isDir ? 0 : extraAttrOf(e.to);
        if (neost::u8::access(e.path.c_str(), F_OK) == 0 || neost::u8::rename(e.to.c_str(), e.path.c_str()) != 0)
            return false;
        if (journalFresh_.erase(e.to)) journalFresh_.insert(e.path);
        journalRename(e.to, e.path);
        content_.replacedAll();
        renameHostEntry(e.to, e.path, bits, isDir);
        return true;
    }
    journalTouch(e.path);
    if (!journalApplying_ && !journal_.empty() && journal_.back().broken) return false;
    const fs::path at = neost::u8::path(e.path);
    const ParentDirTime keep(e.path, !hostTime_);
    const fs::file_status now = fs::symlink_status(at, ec);
    const bool exists = !ec && fs::exists(now);
    // Ce que le programme a écrit et que la restitution efface : copié d'abord (reprise `keep`).
    if (exists && !journalKeep(e.path)) return false;
    journalFresh_.erase(e.path);
    content_.replaced(e.path);
#ifdef _WIN32
    // Windows n'efface pas un fichier en lecture seule ([B] Microsoft Learn, DeleteFileW) : le
    // programme a pu le poser (Fattrib) entre l'état et sa reprise. POSIX n'a pas cette règle.
    if (exists && !fs::is_directory(now)) fs::permissions(at, fs::perms::owner_write, fs::perm_options::add, ec);
#endif
    if (!e.existed) {
        if (exists && !fs::remove(at, ec)) return false;    // un dossier non vide reste : échec
        setExtraAttr(e.path, 0);
        return true;
    }
    if (exists && fs::is_directory(now) != e.dir) {
        if (!fs::remove(at, ec)) return false;
    }
    if (e.dir) {
        if (!fs::is_directory(at, ec) && !fs::create_directory(at, ec)) return false;
    } else {
        // En place (même inode) : un handle de l'hôte encore ouvert dessus le reste.
        if (fs::exists(at, ec)) fs::permissions(at, fs::perms::owner_write, fs::perm_options::add, ec);
        FILE* f = neost::u8::fopenShared(e.path.c_str(), fs::exists(at, ec) ? "rb+" : "wb");
        bool ok = f && (e.data.empty() || std::fwrite(e.data.data(), 1, e.data.size(), f) == e.data.size());
        if (f) ok = std::fclose(f) == 0 && ok;
        if (!ok) return false;
        fs::resize_file(at, e.data.size(), ec);
        if (ec) return false;
    }
    fs::permissions(at, e.perms, ec);
    fs::last_write_time(at, e.mtime, ec);
    setExtraAttr(e.path, e.extra);
    return true;
}

// Copie de secours de `host` avant qu'une reprise `keep` ne l'efface, s'il tient un contenu
// écrit par le programme (journalFresh_). Dans un épisode (cf. hostJournalRollback), la
// première copie d'un chemin reste : c'est le présent (une reprise défait du plus récent au
// plus ancien ; un retour arrière tenu ne rejoue ensuite que des versions plus anciennes).
// Faux si la copie échoue ou dépasse la borne de l'épisode : rien n'est alors défait.
bool GemdosHd::journalKeep(const std::string& host) {
    namespace fs = std::filesystem;
    if (journalKeepDir_.empty() || !journalFresh_.count(host)) return true;
    std::error_code ec;
    const fs::path at = neost::u8::path(host);
    if (!fs::is_regular_file(at, ec)) return true;          // un dossier : son contenu est retenu à part
    // Chemin relatif au dossier monté sous sa forme PHYSIQUE, comme `host` (clampToSandbox) :
    // monté par un lien (/var → /private/var sous macOS, /sdcard sous Android), la forme
    // lexicale donnait « ../.. » ; le repli sur le seul nom confondait alors A\LOG et B\LOG,
    // et la seconde, jugée déjà gardée, était effacée sans copie. Hors du montage (jamais
    // vu) : rien n'est défait plutôt qu'une copie au mauvais nom.
    const fs::path rel = at.lexically_relative(neost::u8::path(physicalCanon(mountedDirectory_)));
    if (rel.empty() || *rel.begin() == "..") {
        neost::log::err("[gemdos] cannot keep %s before taking it back: outside %s\n", host.c_str(), mountedDirectory_.c_str());
        return false;
    }
    const fs::path base = neost::u8::path(journalKeepDir_);
    const fs::path dst = base / rel;
    if (fs::exists(dst, ec)) return true;
    const auto size = fs::file_size(at, ec);
    if (ec || journalKeepBytes_ + size > kJournalKeepBytes) {
        neost::log::err("[gemdos] cannot keep %s before taking it back: too much to keep\n", host.c_str());
        return false;
    }
    const bool fresh = !fs::exists(base, ec);
    fs::create_directories(dst.parent_path(), ec);
    if (ec || !fs::copy_file(at, dst, ec)) {
        neost::log::err("[gemdos] cannot keep %s before taking it back: %s\n", host.c_str(), ec.message().c_str());
        return false;
    }
    journalKeepBytes_ += size;
    journalKept_ = journalKeepDir_;
    if (fresh) {
        // Les plus anciens épisodes de ce dossier monté s'effacent au-delà des bornes (nombre,
        // octets) ; jamais l'épisode en cours.
        std::vector<std::pair<fs::path, std::uintmax_t>> runs;
        std::uintmax_t total = 0;
        for (const auto& d : fs::directory_iterator(base.parent_path(), ec)) {
            if (!d.is_directory(ec) || d.path() == base) continue;
            std::uintmax_t bytes = 0;
            for (const auto& f : fs::recursive_directory_iterator(d.path(), ec))
                if (f.is_regular_file(ec)) bytes += f.file_size(ec);
            runs.emplace_back(d.path(), bytes);
            total += bytes;
        }
        std::sort(runs.begin(), runs.end());
        for (std::size_t i = 0; i < runs.size() && (runs.size() - i >= kJournalKeepFolders || total > kJournalKeepBytes); ++i) {
            fs::remove_all(runs[i].first, ec);
            total -= runs[i].second;
        }
    }
    return true;
}

bool GemdosHd::hostJournalRollback(uint64_t mark, bool keep) {
    if (!journalOn_ || !mark || (keep && journalKeepRoot_.empty())) return false;
    hostJournalSettle(true);
    journalKeepDir_.clear();
    if (keep) {
        // Épisode : les reprises `keep` à moins de kJournalKeepGap l'une de l'autre (un retour
        // arrière tenu en fait une par trame) partagent un dossier, nommé à sa première.
        const auto now = std::chrono::steady_clock::now();
        if (journalKeepEpisode_.empty() || now - journalKeepLast_ > kJournalKeepGap) {
            const std::time_t wall = std::time(nullptr);
            std::tm tm{};
#ifdef _WIN32
            localtime_s(&tm, &wall);
#else
            localtime_r(&wall, &tm);
#endif
            char stamp[32];
            std::strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", &tm);
            std::filesystem::path mounted = neost::u8::path(mountedDirectory_);
            if (!mounted.has_filename()) mounted = mounted.parent_path();
            journalKeepEpisode_ = neost::u8::string(neost::u8::path(journalKeepRoot_) / mounted.filename() / stamp);
            journalKeepBytes_ = 0;
        }
        journalKeepLast_ = now;
        journalKeepDir_ = journalKeepEpisode_;
    }
    std::size_t from = journal_.size();
    while (from > 0 && journal_[from - 1].mark != mark) --from;
    if (from == 0) return false;
    --from;
    for (std::size_t i = from; i < journal_.size(); ++i)
        if (journal_[i].broken) return false;
    // Avant tout changement : l'intervalle du rétablissement devra retenir le présent de
    // chaque chemin (cf. journalTouch). Un fichier devenu trop gros (ou un lien) le cassait
    // EN ROUTE : ce qui était déjà rendu ne revenait plus, l'hôte restait à moitié défait.
    {
        namespace fs = std::filesystem;
        std::set<std::string> seen;
        std::uintmax_t bytes = 0;
        for (std::size_t i = from; i < journal_.size(); ++i)
            for (const auto& e : journal_[i].entries)
                for (const std::string* p : {&e.path, &e.to}) {
                    if (p->empty() || !seen.insert(*p).second) continue;
                    std::error_code ec;
                    const fs::path at = neost::u8::path(*p);
                    const fs::file_status st = fs::symlink_status(at, ec);
                    if (ec || !fs::exists(st) || fs::is_directory(st)) continue;
                    const auto size = fs::is_regular_file(st) ? fs::file_size(at, ec) : kJournalFileMax + 1;
                    if (ec || size > kJournalFileMax || (bytes += size) > kJournalBytesMax) {
                        neost::log::err("[gemdos] host files could not be taken back to the state: %s too large to keep\n",
                                        p->c_str());
                        return false;
                    }
                }
    }
    for (std::size_t i = from; i < journal_.size(); ++i) {
        journalBytes_ -= journal_[i].bytes;
        journalUndone_.push_back(std::move(journal_[i]));
    }
    journal_.erase(journal_.begin() + std::ptrdiff_t(from), journal_.end());
    // L'intervalle du rétablissement : ce qu'il change, retenu pour pouvoir le défaire.
    JournalInterval redo;
    redo.mark = mark;
    journal_.push_back(std::move(redo));
    bool ok = true;
    journalFreshBefore_ = journalFresh_;
    journalRewinding_ = true;
    for (auto in = journalUndone_.rbegin(); ok && in != journalUndone_.rend(); ++in)
        for (auto it = in->entries.rbegin(); ok && it != in->entries.rend(); ++it)
            ok = journalRestore(*it) && !journal_.back().broken;
    journalRewinding_ = false;
    journalKeepDir_.clear();
    journalPending_ = mark;
    if (!ok) {
        neost::log::err("[gemdos] host files could not be taken back to the state: kept as they were\n");
        hostJournalSettle(false);
        return false;
    }
    return true;
}

void GemdosHd::hostJournalSettle(bool loaded) {
    if (!journalPending_) return;
    const uint64_t mark = journalPending_;
    journalPending_ = 0;
    JournalInterval redo = std::move(journal_.back());
    journal_.pop_back();
    std::set<std::string> fresh = std::move(journalFreshBefore_);
    journalFreshBefore_.clear();
    if (loaded) {
        // L'hôte est au point `mark` : un nouvel intervalle sous ce point, le chemin défait
        // est oublié (l'avenir qu'il décrivait n'aura pas lieu).
        journalUndone_.clear();
        JournalInterval fresh;
        fresh.mark = mark;
        journal_.push_back(std::move(fresh));
        return;
    }
    journalApplying_ = true;
    bool ok = !redo.broken;
    for (auto it = redo.entries.rbegin(); ok && it != redo.entries.rend(); ++it) ok = journalRestore(*it);
    journalApplying_ = false;
    if (!ok) neost::log::err("[gemdos] host files could not be restored after a refused state\n");
    journalFresh_ = std::move(fresh);                // le présent revient : ce qui était à copier l'est encore
    for (auto& in : journalUndone_) {
        journalBytes_ += in.bytes;
        journal_.push_back(std::move(in));
    }
    journalUndone_.clear();
}

// -----------------------------------------------------------------------------
//  Noms 8.3 d'un dossier hôte, sans collision (cf. le .hpp)
// -----------------------------------------------------------------------------
std::vector<std::pair<std::string, std::string>> GemdosHd::atariNames(const std::string& dir) {
    std::vector<std::pair<std::string, std::string>> out;   // (hôte, Atari)
    neost::u8::Dir dp(dir);
    if (!dp) return out;
    while (const char* entry = dp.next()) {
        // Le nom Atari vient de la forme recomposée (NFC) ; le nom hôte gardé est celui du
        // disque, octet pour octet : un nom décomposé (NFD) posé sur Linux ou Windows ne
        // s'ouvre que sous cette forme (macOS, lui, accepte les deux).
        std::string n = neost::hostpath::precomposeUtf8(entry);
        if (n == "." || n == "..") continue;
        out.emplace_back(entry, host2atari(n));
    }
    auto upper = [](std::string s) { for (char& c : s) c = (char)toupper((unsigned char)c); return s; };
    // Nom hôte déjà valide en 8.3 (au sens de host2atari) d'abord, puis ordre des octets :
    // le résultat ne dépend pas de l'ordre de readdir, donc pas du système de fichiers.
    std::sort(out.begin(), out.end(), [&](const auto& a, const auto& b) {
        const bool ea = upper(a.first) == a.second, eb = upper(b.first) == b.second;
        if (ea != eb) return ea;
        return a.first < b.first;
    });
    std::vector<std::string> taken;
    for (auto& p : out) {
        const std::string want = upper(p.second);
        if (std::find(taken.begin(), taken.end(), want) == taken.end()) { taken.push_back(want); continue; }
        const size_t dot = p.second.find('.');
        const std::string base = p.second.substr(0, dot), ext = dot == std::string::npos ? "" : p.second.substr(dot);
        for (int n = 1; n < 100000; ++n) {
            const std::string tail = "~" + std::to_string(n);
            std::string alias = base.substr(0, std::min(base.size(), 8 - tail.size())) + tail + ext;
            alias = upper(alias);
            if (std::find(taken.begin(), taken.end(), alias) != taken.end()) continue;
            // L'alias ne doit pas non plus être le nom tronqué d'une entrée encore à venir.
            bool later = false;
            for (const auto& q : out) if (upper(q.second) == alias) { later = true; break; }
            if (later) continue;
            p.second = alias;
            taken.push_back(alias);
            break;
        }
    }
    return out;
}

int GemdosHd::getValidFileHandle(int handle) {
    // Handle standard : la redirection vue par CE processus (la sienne, ou celle qu'il
    // a héritée), -1 s'il pointe vers un handle du TOS.
    if (handle >= 0 && handle < FORCED_HANDLES) return forcedHandle(handle);
    handle -= BASE_FILEHANDLE;
    // Accès croisé à un handle d'un autre processus (bug programme) : toléré comme Hatari.
    if (handle >= 0 && handle < MAX_FILE_HANDLES && fileHandles_[handle].used) return backingHandle(handle);
    return -1;
}

// -----------------------------------------------------------------------------
//  Résolution de lecteur (GemDOS_FindDriveNumber / IsDriveEmulated / …)
// -----------------------------------------------------------------------------
int GemdosHd::findDriveNumber(const std::string& name) {
    if (name.size() >= 2 && name[1] == ':') {
        char letter = (char)toupper((unsigned char)name[0]);
        if (letter >= 'A' && letter <= 'Z') return letter - 'A';
    } else if (name.size() == 4 && name[3] == ':') {
        return 0;
    }
    return currentDrive();
}
bool GemdosHd::isDriveEmulated(int drive) {
    drive -= 2;
    if (drive < 0 || drive >= MAX_HARDDRIVES) return false;
    return emudrives_[drive].used;
}
int GemdosHd::fileName2HardDriveID(const std::string& name) {
    if (active_) {
        int drv = findDriveNumber(name);
        if (isDriveEmulated(drv)) return drv;
    }
    return -1;   // pas un lecteur redirigé → TOS
}

// -----------------------------------------------------------------------------
//  Conversion d'un nom GEMDOS en chemin hôte (port de gemdos.c)
// -----------------------------------------------------------------------------
std::string GemdosHd::matchHostDirEntry(const std::string& path, const std::string& name,
                                        bool pattern, bool onlyInvalid) {
    neost::u8::Dir dir(path);
    if (!dir) return "";
    std::string match, folded;
    int nfolded = 0;
    while (const char* entry = dir.next()) {
        // macOS rend les noms en forme DÉCOMPOSÉE (NFD) : on recompose AVANT de
        // comparer (≙ [D] gemdos.c:1201 @ f0736b24 et 1214). Sans ça, un fichier accentué
        // du lecteur GEMDOS est introuvable depuis le TOS. Le nom RENDU est celui du disque,
        // tel quel : sur Linux et Windows un nom décomposé ne s'ouvre que sous cette forme
        // (fichier venu d'un Mac par une archive ou une clé ; banc libretro
        // gemdos_accented_host_name, CI du 2026-12-19).
        const std::string dnBuf = neost::hostpath::precomposeUtf8(entry);
        const char* dn = dnBuf.c_str();
        // Le programme connaît le nom sous sa forme Atari (atariFormOf) : « CAF\x90.TXT »
        // désigne « CAFÉ.TXT ». Comparé aussi tel quel (noms bruts écrits avant la 0.7.9).
        const std::string dnAtari = atariFormOf(dnBuf);
        const bool converted = dnAtari != dnBuf;
        if (pattern) {
            if (fsfirst_match(name.c_str(), dn, /*subdir=*/false, onlyInvalid)
                || (converted && fsfirst_match(name.c_str(), dnAtari.c_str(), false, onlyInvalid))) { match = entry; break; }
        }
        else if ((strcasecmp(name.c_str(), dn) == 0
                  || (converted && strcasecmp(name.c_str(), dnAtari.c_str()) == 0)) && !nfolded++) folded = entry;
    }
    // Sans masque, un seul nom hôte égal à la casse près : c'est lui. Plusieurs (« abc.txt »
    // et « ABC.TXT » sur un système de fichiers sensible à la casse) : aucun ici, la passe
    // ALIAS d'addPathComponent tranche comme Fsfirst les a nommés (atariNames : le premier
    // dans l'ordre des octets garde le nom 8.3, l'autre prend « ~N »). Prendre le premier
    // venu de readdir rendait l'un des deux inatteignable par le nom que Fsfirst listait.
    if (!pattern && nfolded == 1) match = folded;
    return match;
}

void GemdosHd::addRemainingPath(const std::string& src, std::string& dstpath) {
    size_t i = dstpath.size();
    dstpath += neost::hostpath::atariToUtf8(src);   // ≙ Str_Filename_Atari2Host (cf. atariFormOf)
    for (size_t k = i; k < dstpath.size(); k++)
        if (dstpath[k] == '\\') dstpath[k] = PATHSEP;
}

bool GemdosHd::addPathComponent(std::string& path, const std::string& origname, bool isDir) {
    path.push_back(PATHSEP);
    std::string name = origname;
    int namelen = clip_to_83(name);

    std::string match = matchHostDirEntry(path, name, false);
    if (!match.empty()) { path += match; return true; }

    // Contournement bug TOS 1.02 : dossier de 8 caractères + '.' final.
    if (isDir && namelen == 9 && name[8] == '.') {
        name.resize(8);
        match = matchHostDirEntry(path, name, false);
        if (!match.empty()) { path += match; return true; }
    }

    // Passe ALIAS : le nom 8.3 que Fsfirst rend pour ce dossier (tronqué, « + » pour
    // un caractère invalide, ou « ~N » quand deux noms hôtes se recouvrent). Elle
    // précède les passes à masque, qui prenaient le premier venu de readdir.
    if (path.size() > 1) {
        for (const auto& n : atariNames(path.substr(0, path.size() - 1)))
            if (strcasecmp(n.second.c_str(), name.c_str()) == 0) { path += n.first; return true; }
    }

    // Passe TRONCATURE : un nom Atari a pu être tronqué à 8+3 — on transforme
    // « emulated.too » → « emulated*.too* » etc. et on retente avec un masque.
    // Les '+' (INVALID_CHAR) restent LITTÉRAUX ici (cf. Hatari add_path_component).
    bool usePattern = false;
    int dot = 0;
    while (dot < (int)name.size() && name[dot] != '.') dot++;
    if (namelen - dot > 3) { name.push_back('*'); namelen++; usePattern = true; }
    if (namelen > 8 && (int)name.size() > 8 && name[8] == '.') {
        name.insert(name.begin() + 8, '*'); namelen++; usePattern = true;
    } else if (namelen == 8 && dot >= (int)name.size()) {
        name.push_back('*'); namelen++; usePattern = true;
    }

    if (usePattern) {
        match = matchHostDirEntry(path, name, /*pattern=*/true, /*onlyInvalid=*/false);
        if (!match.empty()) { path += match; return true; }
    }

    // Passe CARACTÈRES INVALIDES : les '+' deviennent des '?' qui ne matchent QUE
    // des caractères réellement invalides côté hôte (onlyInvalid), pour ne pas
    // attraper un nom valide par accident (cf. Hatari, passe séparée de la troncature).
    usePattern = false;
    for (char& c : name) if (c == INVALID_CHAR) { c = '?'; usePattern = true; }
    if (usePattern) {
        match = matchHostDirEntry(path, name, /*pattern=*/true, /*onlyInvalid=*/true);
        if (!match.empty()) { path += match; return true; }
    }

    // Pas trouvé : ajoute le nom (avec conversion de casse éventuelle).
    std::string conv;
    for (char c : origname) {
        if      (caseConv_ == 1) conv.push_back((char)toupper((unsigned char)c));
        else if (caseConv_ == 2) conv.push_back((char)tolower((unsigned char)c));
        else                     conv.push_back(c);
    }
    path += neost::hostpath::atariToUtf8(conv);   // nom créé en UTF-8 (cf. atariFormOf)
    return false;
}


// SÉCURITÉ — canonicalisation PHYSIQUE d'un chemin qui n'existe pas forcément (Fcreate
// crée le fichier APRÈS). realpath() ne s'applique qu'à l'existant : on remonte donc au
// plus long préfixe existant, on le canonicalise, puis on recolle le reste. Indispensable
// face aux LIENS SYMBOLIQUES : la canonicalisation lexicale (makeAbsoluteName) les ignore,
// si bien qu'un simple lien posé dans le dossier monté — cas courant, un raccourci vers
// $HOME — rendait lisible ET inscriptible toute sa cible, hors du bac à sable.
static std::string physicalCanon(const std::string& path) {
    std::string head = path, tail;
    for (;;) {
#if defined(_WIN32)
        // Pas de realpath() : std::filesystem::canonical résout de la même façon les
        // liens (jonctions/liens NTFS) et les « . / .. ». On NORMALISE les séparateurs
        // en '/' derrière, car tout le reste du fichier compare avec PATHSEP — un
        // retour en '\\' ferait échouer le test de préfixe du bac à sable, donc
        // rabattrait chaque accès sur la racine. generic_string() fait exactement ça.
        std::error_code cec;
        const std::filesystem::path cp = std::filesystem::canonical(head, cec);
        const bool ok = !cec;
        std::string res = ok ? cp.generic_string() : std::string();
        if (ok) {
#else
        char* rp = ::realpath(head.c_str(), nullptr);
        if (rp) { std::string res(rp); std::free(rp);
#endif
                  if (!tail.empty()) { if (res.empty() || res.back() != PATHSEP) res.push_back(PATHSEP);
                                       res += tail; }
                  return res; }
        const std::size_t sep = head.rfind(PATHSEP);
        if (sep == std::string::npos || sep == 0) return path;   // rien d'existant : repli
        tail = tail.empty() ? head.substr(sep + 1)
                            : head.substr(sep + 1) + std::string(1, PATHSEP) + tail;
        head.resize(sep);
    }
}

// SÉCURITÉ — garde-fou terminal, INDÉPENDANT du parsing : quel que soit le chemin demandé
// par le programme émulé, le résultat doit rester sous le dossier monté. Appelé aux TROIS
// sorties de createHostFileName — les deux retours anticipés recopient le reste du chemin
// BRUT (« .. » compris) et sautaient donc l'ancien garde placé en fin de fonction.
// Comparaison sur des chemins canonicalisés PHYSIQUEMENT (liens symboliques résolus) et
// préfixe testé SÉPARATEUR INCLUS, sans quoi un dossier frère « …/gemdosEVIL » passerait
// pour « …/gemdos ». En cas d'évasion on rabat sur la racine du lecteur — même issue que
// le clamp « sep >= minlen » des « ..\ » — et on le journalise TOUJOURS : NeoST lance des
// binaires inconnus, une tentative d'évasion est un signal de sécurité, pas une trace.
void GemdosHd::clampToSandbox(const EmuDrive& d, const std::string& gemName, std::string& out) {
    // Sous Windows, std::filesystem::path lit la chaîne comme de l'UTF-8 et LÈVE sur une
    // séquence invalide — or un nom venu de l'invité est en jeu de caractères Atari
    // (É = $90, ü = $81). Non rattrapée, l'exception tuait l'émulateur sur un simple
    // Fopen. Toute exception vaut refus.
    try {
        clampToSandboxUnchecked(d, gemName, out);
    } catch (const std::exception&) {
        neost::log::err("[gemdos] REFUSED: '%s' is not a usable host name\n", gemName.c_str());
        std::string root = d.hdEmuDir;
        addSlash(root);
        out = root + std::string(300, '~') + std::string(1, PATHSEP) + "refused";
    }
}

void GemdosHd::clampToSandboxUnchecked(const EmuDrive& d, const std::string& gemName, std::string& out) {
    std::string root = physicalCanon(d.hdEmuDir);
    addSlash(root);
    // Deux étapes, dans CET ordre : makeAbsoluteName retire d'abord les « .. » (le
    // préfixe existant peut être suivi d'un suffixe INEXISTANT que realpath ne peut pas
    // traiter — « SUB/NOPE/../../../X » ressortait avec ses « .. » intacts et passait le
    // test de préfixe alors que l'OS, lui, les résout hors du bac à sable), puis
    // physicalCanon résout les liens symboliques.
    std::string lex = out;
    makeAbsoluteName(lex);
    const std::string canon = physicalCanon(lex);
    const bool isRoot = (canon.size() + 1 == root.size() && root.compare(0, canon.size(), canon) == 0);
    if (isRoot) { out = canon; return; }
    bool inside = canon.compare(0, root.size(), root) == 0;
    // Lien PENDANT (cible absente, boucle, accès refusé) : realpath échoue dessus, donc
    // physicalCanon le recolle tel quel comme un nom « inexistant » — le préfixe passe,
    // et un fopen("wb+") suivrait pourtant le lien hors du bac à sable. Sous le préfixe
    // résolu il ne reste aucun lien SAUF ceux-là : on les cherche composant par
    // composant, sans les suivre.
    if (inside) {
        std::error_code ec;
        for (std::size_t sep = root.size(); inside; ++sep) {
            sep = canon.find(PATHSEP, sep);
            const std::string part = canon.substr(0, sep);
            if (std::filesystem::is_symlink(std::filesystem::symlink_status(std::filesystem::path(part), ec)))
                inside = false;
            if (sep == std::string::npos) break;
        }
    }
    if (inside) {
        // On ne résout que le dossier PARENT : le dernier composant reste le nom demandé,
        // sans quoi Fdelete/Frename d'un lien agissaient sur sa cible et non sur lui.
        // La cible, elle, vient d'être vérifiée (canon) : l'ouvrir reste sous la racine.
        std::string named = lex;
        while (named.size() > 1 && named.back() == PATHSEP) named.pop_back();
        const std::size_t sep = named.rfind(PATHSEP);
        if (sep == std::string::npos || sep == 0) { out = canon; return; }
        // Parent = racine de lecteur Windows (« E:/FILE ») : garder le séparateur, car
        // « E: » seul désigne le répertoire COURANT de ce lecteur, pas sa racine.
        const bool driveRoot = sep == 2 && named[1] == ':';
        std::string parent = physicalCanon(named.substr(0, driveRoot ? sep + 1 : sep));
        addSlash(parent);
        const std::string kept = parent + named.substr(sep + 1);
        const bool parentIn = kept.compare(0, root.size(), root) == 0;
        out = parentIn ? kept : canon;
        return;
    }
    // Évasion : on rend un chemin qui ne peut PAS exister sous la racine, pour que
    // l'appel hôte échoue (ENOENT → EFILNF/EPTHNF côté GEMDOS). L'ancien rabat sur
    // « racine + nom de base de la cible » désignait un AUTRE fichier : Fdelete d'un
    // lien sortant supprimait l'homonyme de la racine, et un lien pendant posé à la
    // racine restait le lien lui-même. Le composant fait 300 caractères, au-delà de la
    // limite de nom de tous les systèmes de fichiers visés (255) : aucun appel ne peut
    // l'ouvrir NI LE CRÉER — un nom ordinaire, même hors 8.3, l'invité pouvait le créer
    // par Dcreate et y faire converger toutes les tentatives refusées.
    neost::log::err("[gemdos] REFUSED: '%s' escaped the drive (%s)\n",
                    gemName.c_str(), canon.c_str());
    out = root + std::string(300, '~') + std::string(1, PATHSEP) + "refused";
}

void GemdosHd::createHostFileName(int drive, const std::string& gemNameIn, std::string& out) {
    out.clear();
    EmuDrive& d = emudrives_[drive - 2];
    // SÉCURITÉ — normalisation du séparateur. Côté GEMDOS le séparateur est « \ » et
    // « / » est un caractère de nom INVALIDE (cf. filenameInvalidChar, porté de
    // Str_Filename_Invalid_Char) ; côté hôte « / » EST le séparateur. Un nom hostile
    // « ../X » (ou « C:/../X ») traversait donc le parseur ci-dessous intact — aucun
    // strchr('\\') ne le voyait — et ressortait tel quel dans le chemin hôte, où le
    // « .. » était résolu pour de bon : lecture, écriture ET listage hors du dossier
    // monté, avec les droits de l'utilisateur. On le convertit en séparateur GEMDOS
    // dès l'entrée, ce qui le soumet au garde-fou « sep >= minlen » comme tout « ..\ ».
    std::string gemName = gemNameIn;
    for (char& c : gemName) if (c == '/') c = '\\';
    const char* filename = gemName.c_str();
    if (filename[0] == '\0') return;

    // « X:NOM » part du dossier courant de X, comme « NOM » de celui du lecteur
    // courant ; seul un « \ » mène à la racine. [C] TOS 1.04, 2.06 et EmuTOS exécutés
    // (banc A/B : Fopen « A:INNER.TXT » après Dsetpath, Dsetpath « A: » sans effet).
    if (filename[1] == ':') filename += 2;
    if (filename[0] == '\\') out = d.hdEmuDir;
    else                     out = currentPath(drive);

    size_t minlen = d.hdEmuDir.size();
    cleanFileName(out);

    // Nom fini par « \ » ou « \. » : son dernier composant doit être un dossier. Le
    // séparateur perdu, Fcreate « F1.TXT\ » tronquait F1.TXT et Fdelete le détruisait. Le
    // chemin hôte reçoit un composant de plus quand ce n'en est pas un : l'hôte refuse (ENOTDIR,
    // ENOENT). Pas « . » : Windows l'efface du chemin et ouvrirait le fichier.
    // [C] TOS 1.04, 2.06 et EmuTOS exécutés (banc A/B) : aucun appel ne trouve le fichier.
    const size_t last = gemName.find_last_of('\\');
    const bool wantsDir = last != std::string::npos
        && (last + 1 == gemName.size() || gemName.compare(last + 1, std::string::npos, ".") == 0);
    auto finish = [&] {
        clampToSandbox(d, gemNameIn, out);
        if (wantsDir && !dirExists(out)) { addSlash(out); out += '-'; }
    };

    for (;;) {
        while (*filename == '\\') filename++;
        if (filename[0] == '.' && (filename[1] == '\\' || !filename[1])) { filename++; continue; }
        if (filename[0] == '.' && filename[1] == '.' &&
            (filename[2] == '\\' || !filename[2])) {
            size_t sep = out.rfind(PATHSEP);
            if (sep != std::string::npos && sep >= minlen) out.resize(sep);
            filename += 2;
            continue;
        }
        const char* s = strchr(filename, '\\');
        if (s) {
            std::string dirname(filename, (size_t)(s - filename));
            filename = s;
            if (!addPathComponent(out, dirname, true)) {
                addRemainingPath(filename, out);
                finish();                            // le reste du chemin est recopié BRUT (« .. » compris)
                return;
            }
            continue;
        }
        break;
    }

    if (*filename) {
        if (strchr(filename, '?') || strchr(filename, '*')) {
            out.push_back(PATHSEP);
            out += filename;                       // (conversion charset off)
        } else if (!addPathComponent(out, filename, false)) {
            if (trace_) neost::log::err("[gemdos] not found: %s\n", out.c_str());
            finish();
            return;
        }
    }
    finish();
    if (trace_) neost::log::err("[gemdos] %s -> %s\n", gemNameIn.c_str(), out.c_str());
}

// -----------------------------------------------------------------------------
//  Opérations GEMDOS
// -----------------------------------------------------------------------------
bool GemdosHd::gemSetDrv(uint32_t p) {
    // Le mot vient du programme émulé : hors de A..Z, GEMDOS le refuse et le lecteur
    // courant ne change pas. Le retenir tel quel donnait un save-state que son propre
    // contrôle « drive < 26 » refusait ensuite au chargement.
    // Seul l'octet BAS compte : TOS 1 à 3 recopient l'argument dans une variable de 8 bits
    // (TOS 4.04, lui, refuse au-delà de Q:). Sans ce masque, un programme qui empile un
    // mot à octet haut non nul (Riemann II) voyait TOS changer de lecteur et NeoST garder
    // l'ancien. [D] Hatari gemdos.c:1646-1649 @ 36a8acf0 (relevé TOS de Christian Zietz,
    // message du commit 36a8acf0) ; [C] à confirmer sur la ROM TOS 1.04 (Dsetdrv).
    const uint16_t drv = uint16_t(readWord(p) & 0xFF);
    if (drv < 26) currentDrive_ = drv;
    return false;   // redirige aussi vers TOS
}

bool GemdosHd::gemDFree(uint32_t p) {
    uint32_t address = readLong(p);
    int drive = (int16_t)readWord(p + 4);
    if (drive == 0) drive = currentDrive(); else drive--;
    if (!isDriveEmulated(drive)) return false;
    if (!checkArea(address, 16, false)) { setD0(cpu_, GEMDOS_ERANGE); return true; }

    uint64_t total = 32 * 1024, freeC = 16 * 1024;   // défaut : 32 Mo / 16 Mo libres
#if defined(__unix__) || defined(__APPLE__)
    // Espace RÉEL du disque hôte (port GemDOS_DFree, [D] gemdos.c:1658 @ f0736b24) : les
    // valeurs factices trompaient « Informations disque » et tout installeur qui
    // vérifie Dfree avant d'extraire. Clusters de 1 Ko (secteurs 512 × 2, cf. bas).
    {
        struct statvfs sv;
        if (statvfs(emudrives_[drive - 2].hdEmuDir.c_str(), &sv) == 0) {
            const uint64_t frsize = sv.f_frsize ? sv.f_frsize : sv.f_bsize;
            total = sv.f_blocks * frsize / 1024;
            freeC = sv.f_bavail * frsize / 1024;
        }
    }
#elif defined(_WIN32)
    // Même intention que statvfs ci-dessus : sans espace RÉEL, « Informations disque »
    // et les installeurs qui vérifient Dfree avant d'extraire se font tromper par les
    // valeurs factices. GetDiskFreeSpaceExW rend des OCTETS (pas des blocs) et le
    // premier paramètre accepte un dossier quelconque du volume.
    {
        ULARGE_INTEGER avail{}, tot{}, dummy{};
        const std::wstring dir =
            std::filesystem::path(emudrives_[drive - 2].hdEmuDir).wstring();
        if (GetDiskFreeSpaceExW(dir.c_str(), &avail, &tot, &dummy)) {
            total = uint64_t(tot.QuadPart) / 1024;
            freeC = uint64_t(avail.QuadPart) / 1024;
        }
    }
#endif
    {
        unsigned tosMax;
        uint16_t tv = bus_.tosVersion;
        if (tv >= 0x0400) tosMax = 1024 * 1024;
        else if (tv >= 0x0106) tosMax = 512 * 1024;
        else tosMax = 256 * 1024;
        if (total > tosMax) total = tosMax;
        if (freeC > total) freeC = total;
        if (total == 0) total = tosMax;
    }
    flushCache();
    writeLong(address, (uint32_t)freeC);            // clusters libres
    writeLong(address + 4, (uint32_t)total);        // clusters totaux
    writeLong(address + 8, 512);                    // octets/secteur
    writeLong(address + 12, 2);                      // secteurs/cluster (1 Ko)
    setD0(cpu_, GEMDOS_EOK);
    return true;
}

// Nom À CRÉER portant un joker. EmuTOS le refuse toujours ([C] exécuté, banc A/B $168-$16F) ;
// Atari TOS cherche le nom comme un masque et le juge pris dès qu'une entrée y répond
// (TOS 1.04 et 2.06 exécutés : Dcreate « SU* » à côté de SUBD, Frename vers « W?.TXT » à côté
// de W1.TXT → EACCDN, rien ne change ; sans réponse, il crée bien ce nom). L'hôte, lui, prend
// « SU* » pour un nom neuf : Frename « F1.TXT » → « F?.TXT » rendait F1.TXT inouvrable.
bool GemdosHd::jokerTaken(const std::string& name, const std::string& host) {
    if (name.find_first_of("*?") == std::string::npos) return false;
    if (romIsEmuTos()) return true;
    const size_t sep = host.rfind(PATHSEP);
    if (sep == std::string::npos) return false;
    const std::string mask = host.substr(sep + 1);
    for (const auto& n : atariNames(host.substr(0, sep)))
        if (fsfirst_match(mask.c_str(), n.first.c_str(), false) || fsfirst_match(mask.c_str(), n.second.c_str(), false))
            return true;
    return false;
}

bool GemdosHd::gemMkDir(uint32_t p) {
    std::string name;
    if (!getString(readLong(p), name) || name.empty()) return false;
    int drive = fileName2HardDriveID(name);
    if (drive == -1) return false;
    if (writeProtect_) { setD0(cpu_, GEMDOS_EWRPRO); return true; }
    std::string host; createHostFileName(drive, name, host);
    if (jokerTaken(name, host)) { setD0(cpu_, GEMDOS_EACCDN); return true; }
    const ParentDirTime keep(host, !hostTime_);
    journalTouch(host);
    if (neost::u8::mkdir(host.c_str(), 0755) == 0) {
        // Date du dossier créé : l'heure GEMDOS de la machine émulée, comme un Fcreate
        // (cf. gemCreate, emulatedNow) — l'hôte posait la sienne. [C] EmuTOS fsdir.c
        // xmkdir @ 5679730f (entrée datée de current_time/current_date) ; TOS 1.00 à
        // 2.06 et EmuTOS exécutés (tools/run_gemdos_clock.py, Dcreate sur A: et C:).
        // Elle tient ensuite : une entrée créée dedans ne la change pas (ParentDirTime).
        time_t created;
        if (!hostTime_ && emulatedNow(created)) {
            struct utimbuf tb; tb.actime = created; tb.modtime = created;
            neost::u8::utime(host.c_str(), &tb);
        }
        setD0(cpu_, GEMDOS_EOK);
    }
    else setD0(cpu_, errno2gemdos(errno, true));
    return true;
}

bool GemdosHd::gemRmDir(uint32_t p) {
    std::string name;
    if (!getString(readLong(p), name) || name.empty()) return false;
    int drive = fileName2HardDriveID(name);
    if (drive == -1) return false;
    if (writeProtect_) { setD0(cpu_, GEMDOS_EWRPRO); return true; }
    std::string host; createHostFileName(drive, name, host);
    const ParentDirTime keep(host, !hostTime_);
    journalTouch(host);
    if (neost::u8::rmdir(host.c_str()) == 0) setD0(cpu_, GEMDOS_EOK);
    else setD0(cpu_, errno2gemdos(errno, true));
    return true;
}

bool GemdosHd::gemChDir(uint32_t p) {
    std::string name;
    if (!getString(readLong(p), name)) { setD0(cpu_, GEMDOS_EPTHNF); return true; }
    int drive = fileName2HardDriveID(name);
    if (drive == -1) return false;
    if (name.empty()) { setD0(cpu_, GEMDOS_EOK); return true; }

    // Un joker dans le chemin : EPTHNF, dossier courant inchangé. [C] EmuTOS fsdir.c
    // xchdir @ 5679730f (contains_wildcard_characters) ; TOS 1.04, 1.62, 2.06 et EmuTOS
    // exécutés, « SUBD\*.* » comme « *.* » (banc A/B). Le retrait du masque introduit
    // le 2026-07-08 pour le bureau TOS 1.62 n'avait pas de preuve : le bureau ouvre
    // sans alerte les dossiers de A:, que le vrai GEMDOS sert et qui refuse les
    // masques ; lancé depuis un sous-dossier, il passe « C:\SUBD\ » (tracé sous 1.04,
    // 1.62, 2.06). Même résultat sur un masque absent du disque chez [D] Hatari
    // gemdos.c:1967-1972 @ 36a8acf0, qui teste l’existence du chemin hôte.
    if (name.find_first_of("*?") != std::string::npos) { setD0(cpu_, GEMDOS_EPTHNF); return true; }

    std::string host; createHostFileName(drive, name, host);
    cleanFileName(host);
    if (neost::u8::access(host.c_str(), F_OK) != 0) { setD0(cpu_, GEMDOS_EPTHNF); return true; }
    // Dsetpath sur un FICHIER : EPTHNF (−34). [C] TOS 1.04, 2.06 et EmuTOS exécutés ; on
    // rendait 0 et le « dossier » courant devenait un fichier (casse le test « est-ce un
    // dossier ? » par Dsetpath).
    { struct stat dst;
      if (neost::u8::stat(host.c_str(), &dst) != 0 || !S_ISDIR(dst.st_mode)) { setD0(cpu_, GEMDOS_EPTHNF); return true; } }
    addSlash(host);
    makeAbsoluteName(host);

    EmuDrive& d = emudrives_[drive - 2];
    // Préfixe testé SÉPARATEUR INCLUS (comme clampToSandbox) : le test nu laissait
    // passer un frère « <racine>EVIL/ ». Défense en profondeur — host sort toujours
    // de createHostFileName→clampToSandbox, donc déjà sous la racine aujourd'hui.
    std::string root = d.hdEmuDir;
    addSlash(root);
    if (host.compare(0, root.size(), root) == 0) {
        setCurrentPath(drive, host);
        setD0(cpu_, GEMDOS_EOK);
    } else {
        setD0(cpu_, GEMDOS_EPTHNF);
    }
    return true;
}

// Vérifie si le DOSSIER d'un fichier hôte est absent (GemDOS_FilePathMissing).
static bool filePathMissing(std::string fileName) {
    size_t sep = fileName.rfind(PATHSEP);
    if (sep != std::string::npos) {
        fileName.resize(sep);
        if (!dirExists(fileName)) return true;
    }
    return false;
}

bool GemdosHd::gemCreate(uint32_t p) {
    std::string name;
    int mode = readWord(p + 4);
    if (!getString(readLong(p), name) || name.empty()) return false;
    int drive = fileName2HardDriveID(name);
    if (drive == -1) return false;
    if (isVolumeLabel(mode)) { setD0(cpu_, GEMDOS_EFILNF); return true; }
    if (writeProtect_) { setD0(cpu_, GEMDOS_EWRPRO); return true; }
    // Aucun nom à créer au bout du chemin (« SUBD\ », « . », « .. ») : EPTHNF, là où un
    // dossier nommé rend EACCDN. [C] TOS 1.04, 2.06 et EmuTOS exécutés (banc A/B, $170-$173).
    {
        const std::string leaf = name.substr(name.find_last_of("\\/:") + 1);
        if (leaf.empty() || leaf == "." || leaf == "..") { setD0(cpu_, GEMDOS_EPTHNF); return true; }
    }

    std::string host; createHostFileName(drive, name, host);
    int idx = findFreeFileHandle();
    if (idx == -1) { setD0(cpu_, GEMDOS_ENHNDL); return true; }
    const ParentDirTime keep(host, !hostTime_);
    // Fcreate d'un fichier existant le détruit d'abord (ixdel) : même règle que
    // Fdelete pour un fichier encore ouvert ([C] EmuTOS fsopnclo.c ixcreat @ 5679730f).
    // Un dossier ou un fichier en lecture seule est refusé avant, par fopen (EACCDN).
    // Les handles du processus sur l'ancien fichier ne sont déliés qu'APRÈS un fopen
    // réussi : un échec (dossier absent, droits) ne détruit rien.
    bool replaces = false;
    { struct stat st;
      if (neost::u8::stat(host.c_str(), &st) == 0 && !S_ISDIR(st.st_mode) && !hostFileReadOnly(host)) {
          if (openByOther(host)) { setD0(cpu_, GEMDOS_EACCDN); return true; }
          replaces = true;
      } }
#if defined(_WIN32)
    if (replaces) markDeleted(host);   // cf. gemFDelete : fermer avant de tronquer
#endif

    journalTouch(host);
    fileHandles_[idx].fp = neost::u8::fopenShared(host.c_str(), "wb+");
    if (fileHandles_[idx].fp) {
        content_.replaced(host);
#if !defined(_WIN32)
        if (replaces) markDeleted(host);   // fileHandles_[idx] n'est pas encore « used »
#endif
        // Date de l'entrée créée : l'heure GEMDOS de la machine émulée, pas celle de
        // l'hôte. [C] EmuTOS fsopnclo.c ixcreat:190 @ 5679730f (f_td = current_time,
        // current_date). Un Fwrite ne la change pas (cf. gemWrite). Rend aussi la date
        // et l'empreinte du fichier reproductibles d'un run à l'autre (horloge figée du
        // headless). Sans horloge lisible (banc sans Machine) : l'heure de l'hôte. Ce que
        // vaut cette horloge selon le TOS : cf. emulatedNow.
        time_t created;
        if (!hostTime_ && emulatedNow(created)) {
            struct utimbuf tb; tb.actime = created; tb.modtime = created;
            neost::u8::utime(host.c_str(), &tb);
        }
        fileHandles_[idx].readOnly = false;
        if (mode & FA_READONLY) {
            fileHandles_[idx].readOnly = true;
            neost::u8::chmod(host.c_str(), S_IRUSR | S_IRGRP | S_IROTH);
        }
        fileHandles_[idx].used = true;
        std::strcpy(fileHandles_[idx].mode, "wb+");
        fileHandles_[idx].basepage = readLong(actPd_);
        fileHandles_[idx].actualName = host;
        fileHandles_[idx].datimeSet = false;
        fileHandles_[idx].written = true;   // entrée créée : archive à la fermeture
        // Caché/système demandés à la création, archive posée par le TOS. [C] TOS 1.04,
        // 2.06 et EmuTOS exécutés : Fattrib rend $20 (et $21 pour un Fcreate(…, 1)).
        setExtraAttr(host, (uint8_t)((mode & (FA_HIDDEN | FA_SYSTEM)) | FA_ARCHIVE));
        setD0(cpu_, idx + BASE_FILEHANDLE);
        return true;
    }
    if (errno == EACCES || errno == EROFS || errno == EPERM || errno == EISDIR) {
        setD0(cpu_, GEMDOS_EACCDN); return true;
    }
    if (errno == ENOTDIR || filePathMissing(host)) { setD0(cpu_, GEMDOS_EPTHNF); return true; }
    setD0(cpu_, GEMDOS_EFILNF);
    return true;
}

bool GemdosHd::gemOpen(uint32_t p) {
    std::string name;
    int mode = readWord(p + 4) & 3;
    if (!getString(readLong(p), name) || name.empty()) return false;
    int drive = fileName2HardDriveID(name);
    // INF virtuel : intercepté sur TOUT lecteur, A: compris (GemDOS_Open, bToTos).
    const bool toTos = drive == -1;
    if (toTos && !infFile_) return false;

    int idx = findFreeFileHandle();
    if (idx == -1) {
        if (toTos) return false;
        setD0(cpu_, GEMDOS_ENHNDL); return true;
    }
    if (infFile_ && infNameMatches(name)) {
        neost::log::err("[gemdos] autostart: virtual %s served for %s\n",
                        name.c_str(), autoPrg_.c_str());
        fileHandles_[idx].fp = infFile_;
        fileHandles_[idx].readOnly = true;
        fileHandles_[idx].used = true;
        std::strcpy(fileHandles_[idx].mode, "rb");
        fileHandles_[idx].basepage = readLong(actPd_);
        fileHandles_[idx].actualName.clear();
        fileHandles_[idx].datimeSet = false;
        fileHandles_[idx].written = false;
        setD0(cpu_, idx + BASE_FILEHANDLE);
        return true;
    }
    if (toTos) return false;

    std::string host; createHostFileName(drive, name, host);
    // Fopen d'un DOSSIER : EFILNF, la recherche se fait avec FA_NORM ([C] EmuTOS
    // fsopnclo.c ixopen @ 5679730f ; TOS 1.04, 1.62, 2.06 et EmuTOS exécutés, banc
    // A/B). fopen() rendait EISDIR → EACCDN, comme [D] Hatari gemdos.c:2277-2281 @ 36a8acf0 : écart voulu.
    { struct stat st;
      if (neost::u8::stat(host.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) { setD0(cpu_, GEMDOS_EFILNF); return true; } }
    // [C] TOS 1.04, TOS 2.06 et EmuTOS exécutés (même programme depuis une disquette .st, vrai GEMDOS) : ouvrir en écriture (mode 1
    //     ou 2) un fichier en lecture seule échoue À L'OUVERTURE par EACCDN. On rendait un
    //     handle dont chaque Fwrite échouait ensuite. Le lecteur protégé en bloc
    //     (writeProtect_) garde son ouverture en lecture, comme un disque à languette.
    if (!writeProtect_ && (mode & 3) != 0 && hostFileReadOnly(host)) {
        setD0(cpu_, GEMDOS_EACCDN); return true;
    }
    const char* modeStr;
    if (writeProtect_ ||
        (neost::u8::access(host.c_str(), F_OK) == 0 && neost::u8::access(host.c_str(), W_OK) != 0)) {
        modeStr = "rb";
        fileHandles_[idx].readOnly = true;
    } else {
        modeStr = "rb+";
        fileHandles_[idx].readOnly = (mode == 0);
    }
    fileHandles_[idx].fp = neost::u8::fopenShared(host.c_str(), modeStr);

    if (fileHandles_[idx].fp) {
        fileHandles_[idx].used = true;
        std::strcpy(fileHandles_[idx].mode, modeStr);
        fileHandles_[idx].basepage = readLong(actPd_);
        fileHandles_[idx].actualName = host;
        fileHandles_[idx].datimeSet = false;
        fileHandles_[idx].written = false;
        setD0(cpu_, idx + BASE_FILEHANDLE);
        return true;
    }
    if (errno == EACCES || errno == EROFS || errno == EPERM || errno == EISDIR)
        setD0(cpu_, GEMDOS_EACCDN);
    else
        // Dossier absent compris : Fopen rend EFILNF (−33) sur les trois TOS, là où
        // Fcreate rend EPTHNF (même source [C]).
        setD0(cpu_, GEMDOS_EFILNF);
    return true;
}

bool GemdosHd::gemClose(uint32_t p) {
    const int raw = readWord(p);
    int handle = getValidFileHandle(raw);
    if (handle < 0) return false;
    if (raw >= 0 && raw < FORCED_HANDLES) {
        // Handle standard redirigé : il revient à son défaut pour CE processus, et le
        // fichier reste ouvert pour son propre handle (compteur d'usage du TOS).
        // [C] EmuTOS fsopnclo.c xclose @ 5679730f — get_default_handle, puis f_use--.
        setForcedHandle(raw, -1);
        setD0(cpu_, GEMDOS_EOK);
        return true;
    }
    // Fichier détruit par son propriétaire pendant qu'il était ouvert : l'OFD est déjà
    // délié, ixclose ne le retrouve plus et rend EINTRN ; l'entrée est libérée quand
    // même. [C] EmuTOS fsopnclo.c ixclose:565 @ 5679730f ; TOS 1.04, 1.62, 2.06 et
    // EmuTOS exécutés (banc A/B : Fdelete puis Fclose → −65).
    const bool deleted = fileHandles_[handle].deleted;
    const int result = closeFileHandle(raw - BASE_FILEHANDLE, true);
    setD0(cpu_, deleted ? GEMDOS_EINTRN : result);
    return true;
}

bool GemdosHd::gemRead(uint32_t p) {
    int handle = readWord(p);
    uint32_t size = readLong(p + 2);
    uint32_t addr = readLong(p + 6);
    if ((handle = getValidFileHandle(handle)) < 0) return false;
    // [F] Fichier détruit pendant qu'il était ouvert (cf. FileHandle::deleted) : le TOS
    // lit encore un OFD délié dont les clusters sont libérés — résultat indéfini. [B] Rainbow TOS
    // Release Notes, p. PDF 33 : TOS 1.04 ferme le fichier mais oublie son handle, qui survit.
    // EINTRN ici, comme son Fclose. Tranché par : le même appel sur un vrai TOS.
    if (fileHandles_[handle].deleted) { setD0(cpu_, GEMDOS_EINTRN); return true; }

    // Taille négative : −1 sous TOS 1.x-3.x (banc A/B), 0 sous EmuTOS, qui la compare
    // en signé au reste du fichier ([C] EmuTOS fsio.c ixread @ 5679730f ; exécuté).
    // TOS 4.0x la lit NON signée : Fread(h, -1, buf) lit jusqu'à la fin du fichier ([C] TOS
    // 4.04 exécuté sur une disquette, son propre GEMDOS rend la taille du fichier : banc
    // run_falcon_demos.py, cas tos4-fread-all ; [D] Hatari gemdos.c:2369-2403 @ 36a8acf0,
    // même lecture). Delta (Lineout) charge ainsi ses modules.
    if (bus_.tosVersion < 0x400 && (size & 0x80000000) && !romIsEmuTos()) { setD0(cpu_, -1); return true; }
    const bool signedSize = romIsEmuTos();

    FILE* fp = fileHandles_[handle].fp;
    off_t cur = ftello(fp);
    if (cur == -1 || fseeko(fp, 0, SEEK_END) != 0) { setD0(cpu_, GEMDOS_E_SEEK); return true; }
    off_t fsize = ftello(fp);
    if (fseeko(fp, cur, SEEK_SET) != 0 || fsize == -1) { setD0(cpu_, GEMDOS_E_SEEK); return true; }
    off_t left = fsize - cur;
    if (size == 0 || (signedSize && (int32_t)size < 0) || left <= 0) { setD0(cpu_, 0); return true; }
    // Réduire la demande avant de convertir : 4 Gio restants ne valent pas 0 octet.
    // [D] Hatari src/gemdos.c:2392-2404 @ 36a8acf0 tronque le reste avant la comparaison.
    if (uint64_t(left) < size) size = uint32_t(left);
    if (!checkArea(addr, size, false)) { setD0(cpu_, GEMDOS_ERANGE); return true; }

    long nread;
    uint8_t* dst = bus_.hostRamPtr(addr, size);
    if (dst) {
        nread = (long)fread(dst, 1, size, fp);
        // Carte de chaleur : transfert par pointeur → Master/hôte (le repli octet
        // par octet ci-dessous passe par writeByte, noté par le Bus).
        if (nread > 0 && bus_.heatSink())
            bus_.heatNoteHostRange(addr, uint32_t(nread), true, HeatMap::Source::Host);
    } else {
        std::vector<uint8_t> tmp(size);
        nread = (long)fread(tmp.data(), 1, size, fp);
        for (long i = 0; i < nread; i++) writeByte(addr + i, tmp[i]);
    }
    flushCache();
    if (ferror(fp)) { setD0(cpu_, errno2gemdos(errno, false)); clearerr(fp); }
    else setD0(cpu_, (int32_t)nread);
    return true;
}

bool GemdosHd::gemWrite(uint32_t p) {
    int handle = readWord(p);
    int32_t size = (int32_t)readLong(p + 2);
    uint32_t addr = readLong(p + 6);
    int fh = getValidFileHandle(handle);
    if (fh < 0) return false;                          // (mode test sans TOS omis)
    if (fileHandles_[fh].deleted) { setD0(cpu_, GEMDOS_EINTRN); return true; }   // [F] cf. gemRead
    if (writeProtect_) { setD0(cpu_, GEMDOS_EWRPRO); return true; }
    FILE* fp = fileHandles_[fh].fp;
    // Taille NÉGATIVE → ERANGE comme Hatari (le Size int32 négatif y échoue au
    // contrôle mémoire non-signé, [D] gemdos.c:2477 @ f0736b24) ; l'ancien « size = 0 » rendait
    // D0=0 (« 0 octet écrit ») pour une longueur qui a débordé en négatif.
    if (size < 0) { setD0(cpu_, GEMDOS_ERANGE); return true; }
    if (!checkArea(addr, size, /*allowRom=*/true)) { setD0(cpu_, GEMDOS_ERANGE); return true; }

    const uint8_t* src = bus_.hostRamPtr(addr, size);
    if (src && size > 0 && bus_.heatSink())   // carte de chaleur, cf. gemRead
        bus_.heatNoteHostRange(addr, uint32_t(size), false, HeatMap::Source::Host);
    std::vector<uint8_t> tmp;
    if (!src && size > 0) {
        tmp.resize(size);
        for (int i = 0; i < size; i++) tmp[i] = readByte(addr + i);
        src = tmp.data();
    }
    // La date de l'entrée ne bouge pas avec un Fwrite : le TOS la garde dans l'OFD (lue à
    // l'ouverture, posée par Fcreate ou Fdatime) et la recopie à la fermeture. [C] EmuTOS
    // fsopnclo.c ixclose:538 @ 5679730f (memcpy de o_td) ; TOS 1.04, 2.06 et EmuTOS
    // exécutés depuis une disquette (banc A/B : Fdatime avant Fwrite gardé ; 2026-11-12 :
    // fichier existant rouvert, récrit et fermé, date inchangée). L'hôte, lui, la met à
    // son heure à chaque écriture : on la rétablit, ce qui garde aussi la date et
    // l'empreinte du fichier indépendantes de l'horloge murale. [D] Hatari (GemDOS_Write @ f0736b24) laisse l'heure hôte.
    namespace stdfs = std::filesystem;
    std::error_code tec;
    const auto entryTime = hostTime_ ? stdfs::file_time_type{}
                                     : stdfs::last_write_time(fileHandles_[fh].actualName, tec);
    const bool keepTime = !hostTime_ && !tec;
    if (fseeko(fp, 0, SEEK_CUR) != 0) {
        setD0(cpu_, errno2gemdos(errno, false));
        clearerr(fp);
        return true;
    }
    // Suivi du contenu (garde des états) : rien à payer tant qu'aucun état n'a été sauvé avec
    // ce fichier ouvert.
    const std::string& hostName = fileHandles_[fh].actualName;
    const bool tracked = size > 0 && content_.tracked(hostName);
    const GemdosContent::GuestEdit edit(content_, tracked ? hostName : std::string());
    const off_t at = tracked ? ftello(fp) : 0;
    if (src) journalTouch(hostName);
    long nwritten = src ? (long)fwrite(src, 1, size, fp) : 0;
    if (tracked && nwritten > 0) content_.wrote(hostName, int64_t(at), nwritten);
    // Un fwrite mis en tampon peut réussir même si l'hôte refuse ensuite les octets.
    if (ferror(fp) || fflush(fp) != 0) {
        setD0(cpu_, errno2gemdos(errno, false));
        clearerr(fp);
    } else {
        setD0(cpu_, (int32_t)nwritten);
    }
    if (nwritten > 0) fileHandles_[fh].written = true;
    if (keepTime && nwritten > 0) stdfs::last_write_time(fileHandles_[fh].actualName, entryTime, tec);
    return true;
}

bool GemdosHd::gemFDelete(uint32_t p) {
    std::string name;
    if (!getString(readLong(p), name) || name.empty()) return false;
    int drive = fileName2HardDriveID(name);
    if (drive == -1) return false;
    if (writeProtect_) { setD0(cpu_, GEMDOS_EWRPRO); return true; }
    std::string host; createHostFileName(drive, name, host);
    // [B] Rainbow TOS Release Notes (Atari, 7 août 1989), p. PDF 32 : lecture seule « Denies delete
    // and open for write ».
    // [C] TOS 1.04, TOS 2.06 et EmuTOS exécutés (même programme depuis une disquette .st, vrai GEMDOS) : Fdelete d'un fichier en
    //     lecture seule rend EACCDN (−36). unlink() ne regarde que les droits du DOSSIER
    //     et détruisait le fichier. [D] Hatari gemdos.c:2560 @ f0736b24 a le même défaut.
    if (hostFileReadOnly(host)) { setD0(cpu_, GEMDOS_EACCDN); return true; }
    // Un DOSSIER n'est pas un fichier pour Fdelete : la recherche se fait avec
    // FA_NORM (sans FA_SUBDIR) et ne le trouve pas → EFILNF, pas EACCDN.
    // [C] EmuTOS fsopnclo.c ixunlink @ 5679730f ; TOS 1.04, 1.62, 2.06 et EmuTOS
    // exécutés (banc A/B). [D] Hatari rend l'errno d'unlink (EACCDN, gemdos.c:2566 @ 36a8acf0) : écart voulu.
    { struct stat st;
      if (neost::u8::stat(host.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) { setD0(cpu_, GEMDOS_EFILNF); return true; } }
    // [B] Fichier ouvert par un autre processus : refusé (mêmes notes, p. PDF 33).
    if (openByOther(host)) { setD0(cpu_, GEMDOS_EACCDN); return true; }
    const ParentDirTime keep(host, !hostTime_);
    journalTouch(host);
#if defined(_WIN32)
    markDeleted(host);                 // Windows ne détruit pas un fichier encore ouvert
    const bool gone = neost::u8::unlink(host.c_str()) == 0;
#else
    const bool gone = neost::u8::unlink(host.c_str()) == 0;
    if (gone) markDeleted(host);
#endif
    if (gone) { content_.replaced(host); setExtraAttr(host, 0); setD0(cpu_, GEMDOS_EOK); }
    // Un fichier pris pour un dossier (« F1.TXT\X », « F1.TXT\ ») : introuvable, comme un
    // dossier absent. [C] TOS 1.04, 2.06 et EmuTOS exécutés (banc A/B, $14F-$157).
    else setD0(cpu_, errno == ENOTDIR ? GEMDOS_EFILNF : errno2gemdos(errno, false));
    return true;
}

bool GemdosHd::gemLSeek(uint32_t p) {
    // ftello/fseeko (off_t 64 bits) comme gemRead : ftell/fseek plafonnent à 2 Go
    // sous Windows x64 (LLP64, long = 32 bits) — un fichier hôte ≥ 2 Go faussait
    // fileSize et la borne dest. L'interface GEMDOS reste 32 bits signés (D0).
    off_t offset = (int32_t)readLong(p);
    int handle = readWord(p + 4);
    int mode = readWord(p + 6);
    if ((handle = getValidFileHandle(handle)) < 0) return false;
    if (fileHandles_[handle].deleted) { setD0(cpu_, GEMDOS_EINTRN); return true; }   // [F] cf. gemRead
    // Mode inconnu : EINVFN (−32), pas ERANGE (même source [C]).
    if (mode > 2) { setD0(cpu_, GEMDOS_EINVFN); return true; }
    FILE* fp = fileHandles_[handle].fp;
    const off_t oldPos = ftello(fp);
    if (oldPos < 0 || fseeko(fp, 0, SEEK_END) != 0) { setD0(cpu_, GEMDOS_E_SEEK); return true; }
    const off_t fileSize = ftello(fp);
    if (fseeko(fp, oldPos, SEEK_SET) != 0 || fileSize < 0) { setD0(cpu_, GEMDOS_E_SEEK); return true; }
    const off_t base = mode == 0 ? 0 : (mode == 1 ? oldPos : fileSize);
    // Le résultat est une position signée dans D0. Borner avant l'addition évite
    // aussi de déborder si le fichier hôte approche la limite de off_t.
    const off_t limit = std::min<off_t>(fileSize, INT32_MAX);
    if (offset < -base || offset > limit - base) {
        setD0(cpu_, GEMDOS_ERANGE);
        return true;
    }
    const off_t dest = base + offset;
    if (fseeko(fp, dest, SEEK_SET) != 0) { setD0(cpu_, GEMDOS_E_SEEK); return true; }
    setD0(cpu_, int32_t(dest));
    return true;
}

bool GemdosHd::gemFattrib(uint32_t p) {
    std::string name;
    int rwflag = readWord(p + 4);
    int attrib = readWord(p + 6);
    if (!getString(readLong(p), name) || name.empty()) return false;
    int drive = fileName2HardDriveID(name);
    if (drive == -1) return false;

    std::string host; createHostFileName(drive, name, host);
    if (isVolumeLabel(attrib)) { setD0(cpu_, GEMDOS_EFILNF); return true; }
    struct stat st;
    if (neost::u8::stat(host.c_str(), &st) != 0) {
        // Dossier absent : EFILNF chez Atari (TOS 1.04, 2.06 exécutés), EPTHNF chez
        // EmuTOS ([C] fsdir.c xchmod @ 5679730f, findit échoue ; exécuté).
        setD0(cpu_, romIsEmuTos() && filePathMissing(host) ? GEMDOS_EPTHNF : GEMDOS_EFILNF);
        return true;
    }
    mode_t mode = st.st_mode;

    // Fattrib sur un DOSSIER : EFILNF sur les trois TOS (même source [C]) — on rendait $10.
    if (S_ISDIR(mode)) { setD0(cpu_, GEMDOS_EFILNF); return true; }
    if (rwflag == 0) { setD0(cpu_, convertAttribute(mode, host.c_str()) | extraAttrOf(host)); return true; }
    if (writeProtect_) { setD0(cpu_, GEMDOS_EWRPRO); return true; }

    const GemdosContent::GuestEdit edit(content_, host);
    if (attrib & FA_DIR) {
        if (!S_ISDIR(mode)) { setD0(cpu_, GEMDOS_EPTHNF); return true; }
    } else {
        if (S_ISDIR(mode)) { setD0(cpu_, GEMDOS_EFILNF); return true; }
    }
    mode &= S_IRWXU | S_IRWXG | S_IRWXO;
    if (attrib & FA_READONLY) mode &= ~(mode_t)(S_IWUSR | S_IWGRP | S_IWOTH);
    else mode |= S_IWUSR;
    journalTouch(host);
    if (neost::u8::chmod(host.c_str(), mode) == 0) {
        // Caché, système et archive : retenus pour la session (cf. extraAttr_).
        setExtraAttr(host, (uint8_t)attrib);
        setD0(cpu_, attrib);
        return true;
    }
    setD0(cpu_, errno2gemdos(errno, (attrib & FA_DIR) != 0));
    return true;
}

// [C] TOS 1.04 US : après Fforce(1, fichier), Fdup(1) donne un nouveau
// handle qui écrit dans le même fichier à la position courante.
bool GemdosHd::gemDup(uint32_t p) {
    const int source = forcedHandle(readWord(p));
    if (source < 0) return false;   // le TOS gère ses propres périphériques et fichiers
    const int idx = findFreeFileHandle();
    if (idx < 0) { setD0(cpu_, GEMDOS_ENHNDL); return true; }
    auto& alias = fileHandles_[idx];
    alias = {};
    alias.used = true;
    alias.aliasOf = source;
    alias.basepage = currentBasepage();
    setD0(cpu_, idx + BASE_FILEHANDLE);
    return true;
}

int GemdosHd::gemForce(uint32_t p) {
    // L'appel que la cartouche relance pour la sonde (ci-dessous) va au TOS tel quel.
    if (bus_.normalizeAddress(callingPC_) == CART_RETRAP_RET) return false;
    // Mots SIGNÉS : un handle BIOS (CON = −1, AUX = −2, PRN = −3) est négatif.
    int std_ = (int16_t)readWord(p);
    int own = (int16_t)readWord(p + 2);
    if (own >= 0 && std_ > own) std::swap(std_, own);   // arguments inversés, comme Hatari (grade D)
    // [B] Ordre documenté, Fforce(stdh, nonstdh) : GEMDOS Reference Manual (Atari, 7 mars 1990), p. PDF 32.
    if (std_ < 0 || std_ >= FORCED_HANDLES) return false;  // le TOS rend EIHNDL
    if (own >= 0 && own < 6) return false;   // handle standard : EIHNDL, rien ne change ([C] ixforce)
    const int idx = own >= BASE_FILEHANDLE ? getValidFileHandle(own) : -1;
    // Handle de la plage hôte mais fermé (ou au-delà) : le TOS ne le connaît pas et rend
    // EIHNDL sans toucher au handle standard ([C] EmuTOS fshand.c ixforce @ 5679730f :
    // getofd échoue avant toute écriture de p_uft ; TOS 1.04 exécuté, banc A/B). On
    // annulait la redirection en passant la main : une sortie redirigée repartait à l'écran.
    if (idx < 0 && own >= BASE_FILEHANDLE) { setD0(cpu_, -37 /* EIHNDL */); return true; }
    if (idx < 0) {
        // Handle du TOS (CON, un fichier du TOS, un Fdup(1) sauvé avant la redirection) :
        // c'est le TOS qui reprend ce handle standard pour CE processus. Notre redirection
        // vers un fichier hôte tombe pour lui seul : un parent garde la sienne, un enfant
        // à naître hérite de la nouvelle. [C] EmuTOS fshand.c ixforce, proc.c
        // init_pd_files @ 5679730f (p_uft par processus, recopié à la création) ; TOS
        // 1.04, 1.62, 2.06 et EmuTOS exécutés (banc A/B : Fforce(1, CON) dans un enfant).
        if (forcedHandle(std_) < 0) return false;   // rien à défaire : le TOS seul
        // ... mais seulement si le TOS ACCEPTE ce handle. [C] EmuTOS fshand.c ixforce
        // @ 5679730f : un handle ≥ 6 que getofd ne connaît pas (fermé, jamais ouvert, hors
        // table) rend EIHNDL AVANT d'écrire p_uft ; un négatif est rangé tel quel. Atari
        // TOS a ses propres bornes (table de 40 ou 75 handles selon la version) : plutôt
        // que de les modéliser par ROM, on lui pose la question. Même mécanisme que Pexec :
        // l'appel est recopié sous la pile superviseur et la cartouche le relance (trap #1
        // à $FA0038, servi par le TOS : cf. CART_RETRAP_RET) ; refusé (D0 < 0), elle rend
        // la main avec l'erreur du TOS et la redirection hôte reste ; accepté (D0 = 0),
        // elle exécute l'opcode 9 → forceAccepted, qui la défait. TOS 1.04, 2.06 et
        // EmuTOS exécutés (banc A/B, Fforce(1, handle du TOS fermé) sous redirection).
        const uint32_t a7 = reg(15) - 16;          // 16 octets : la cartouche fait lea 16(sp)
        setAreg(7, a7);
        flushCache();
        writeWord(a7, 0x46);
        writeWord(a7 + 2, readWord(p));            // l'ordre de l'appelant : le TOS juge
        writeWord(a7 + 4, readWord(p + 2));
        for (uint32_t o = 6; o < 16; o += 2) writeWord(a7 + o, 0);
        savedPexecParams_ = FFORCE_PROBE | uint32_t(std_) << 16;
        return -1;
    }
    setForcedHandle(std_, idx);
    setD0(cpu_, GEMDOS_EOK);
    return true;
}

// Le TOS a accepté le Fforce sondé par gemForce : le handle standard est désormais le
// sien, la redirection hôte de CE processus tombe. D0 (= 0, celui du TOS) est rendu tel
// quel à l'appelant (Z → rte).
void GemdosHd::forceAccepted() {
    const int std_ = int((savedPexecParams_ >> 16) & 0xFF);
    savedPexecParams_ = 0;
    if (forcedHandle(std_) >= 0) setForcedHandle(std_, -1);
    uint16_t sr = getSR();
    sr &= ~SR_OVERFLOW;
    sr |= SR_ZERO;
    setSR(sr);
}

std::string GemdosHd::atariPathForHost(const std::string& root, const std::string& relative) {
    std::string path, walk = root;
    cleanFileName(walk);
    for (size_t pos = 0; pos < relative.size();) {
        size_t next = relative.find(PATHSEP, pos);
        if (next == std::string::npos) next = relative.size();
        const std::string comp = relative.substr(pos, next - pos);
        pos = next + 1;
        if (comp.empty()) continue;
        std::string atari = host2atari(comp);
        for (const auto& n : atariNames(walk)) if (n.first == comp) { atari = n.second; break; }
        walk += PATHSEP; walk += comp;
        path += '\\'; path += atari;
    }
    return path;
}

bool GemdosHd::gemGetDir(uint32_t p) {
    uint32_t address = readLong(p);
    int drive = readWord(p + 4);
    if (drive == 0) drive = currentDrive(); else drive--;
    if (!isDriveEmulated(drive)) return false;

    EmuDrive& d = emudrives_[drive - 2];
    const std::string& cur = currentPath(drive);
    std::string rel = cur.substr(std::min(d.hdEmuDir.size(), cur.size()));
    // Chaque composant rendu sous son nom 8.3 (celui que Fsfirst liste et que Dsetpath
    // accepte), pas sous le nom hôte : « \LongDirectoryName » sortait tel quel, en
    // débordant le tampon de 64 octets que le TOS garantit. [C] banc A/B.
    const std::string path = atariPathForHost(d.hdEmuDir, rel);
    int len = (int)path.size() + 1;
    if (!checkArea(address, len, false)) { setD0(cpu_, GEMDOS_ERANGE); return true; }
    flushCache();
    for (int i = 0; i < len; i++) {
        char c = (i < (int)path.size()) ? path[i] : '\0';
        writeByte(address + i, (uint8_t)c);
    }
    setD0(cpu_, GEMDOS_EOK);
    return true;
}

// -----------------------------------------------------------------------------
//  DTA : Fsfirst / Fsnext (port de PopulateDTA / GemDOS_SFirst / GemDOS_SNext)
// -----------------------------------------------------------------------------
GemdosHd::DtaResult GemdosHd::populateDTA(InternalDta& iDTA, const std::string& fname,
                                          const std::string& atari, uint32_t dtaGemdos) {
    std::string tempstr = iDTA.path + std::string(1, PATHSEP) + fname;
    struct stat st;
    if (neost::u8::stat(tempstr.c_str(), &st) != 0)
        return errno == ENOENT ? DtaResult::Skip : DtaResult::Error;

    int nFileAttr = convertAttribute(st.st_mode, tempstr.c_str());
    if (!S_ISDIR(st.st_mode)) nFileAttr |= extraAttrOf(tempstr);
    // Règle du TOS : une entrée d'attribut nul passe toujours, les autres doivent
    // partager un bit avec le masque augmenté d'archive et lecture seule — d'où le
    // fichier caché ET archivé listé par un masque 0. [B] Rainbow TOS Release Notes (Atari,
    // 7 août 1989), p. PDF 32 (p. 40) : « (!fa && (ia != 8)) || ((ia | 0x21) & fa) ». [C] EmuTOS
    // fsdir.c match() et ixsfirst @ 5679730f.
    int nAttrMask = iDTA.dta_attrib | IGNORED_FILE_ATTRIBS;
    if (nFileAttr != 0 && !(nAttrMask & nFileAttr)) return DtaResult::Skip;

    uint16_t tw, dw; dateTime2Tos(st.st_mtime, tw, dw);
    flushCache();
    writeLong(dtaGemdos + 26, S_ISDIR(st.st_mode) ? 0u : (uint32_t)st.st_size);   // dta_size (0 pour un dossier, comme en FAT)
    writeWord(dtaGemdos + 22, tw);                       // dta_time
    writeWord(dtaGemdos + 24, dw);                       // dta_date
    writeByte(dtaGemdos + 21, (uint8_t)nFileAttr);       // dta_attrib
    for (int i = 0; i < TOS_NAMELEN; i++)                // dta_name[14]
        writeByte(dtaGemdos + 30 + i, (uint8_t)(i < (int)atari.size() ? atari[i] : 0));
    return DtaResult::Ok;
}

bool GemdosHd::gemSNext(bool /*trace*/) {
    uint32_t dtaGemdos = readLong(readLong(actPd_) + 0x20);   // BASEPAGE_OFFSET_DTA
    if (!checkArea(dtaGemdos, 44, false)) { setD0(cpu_, GEMDOS_EINTRN); return true; }

    if (readLong(dtaGemdos + 2) != DTA_MAGIC_NUMBER) return false;   // DTA TOS
    uint16_t index = readWord(dtaGemdos + 0);
    if (index >= dtas_.size() || !dtas_[index].used) {
        setD0(cpu_, GEMDOS_ENMFIL); return true;
    }
    if (isVolumeLabel(dtas_[index].dta_attrib)) { setD0(cpu_, GEMDOS_ENMFIL); return true; }

    InternalDta& dta = dtas_[index];
    DtaResult result;
    do {
        if (dta.centry >= (int)dta.found.size()) {
            if (bus_.tosVersion < 0x0400) { flushCache(); writeByte(dtaGemdos + 30, 0); }
            setD0(cpu_, GEMDOS_ENMFIL);
            return true;
        }
        const size_t k = (size_t)dta.centry++;
        result = populateDTA(dta, dta.found[k],
                             k < dta.atari.size() ? dta.atari[k] : host2atari(dta.found[k]), dtaGemdos);
    } while (result == DtaResult::Skip);

    setD0(cpu_, result == DtaResult::Error ? GEMDOS_EINTRN : GEMDOS_EOK);
    return true;
}

bool GemdosHd::gemSFirst(uint32_t p) {
    std::string name;
    uint16_t attrib = readWord(p + 4);
    if (!getString(readLong(p), name)) return false;
    int drive = fileName2HardDriveID(name);
    if (drive == -1) return false;

    std::string host; createHostFileName(drive, name, host);
    uint32_t dtaGemdos = readLong(readLong(actPd_) + 0x20);
    if (!checkArea(dtaGemdos, 44, false)) { setD0(cpu_, GEMDOS_EINTRN); return true; }
    flushCache();

    uint16_t useidx;
    if (readLong(dtaGemdos + 2) == DTA_MAGIC_NUMBER) {
        useidx = readWord(dtaGemdos + 0);
        if (useidx >= dtas_.size() || dtas_[useidx].addr != dtaGemdos) useidx = dtaIndex_;
    } else {
        writeLong(dtaGemdos + 2, DTA_MAGIC_NUMBER);
        useidx = dtaIndex_;
    }
    writeWord(dtaGemdos + 0, useidx);

    if (dtas_[useidx].used) clearInternalDTA(useidx);
    dtas_[useidx].used = true;
    dtas_[useidx].addr = dtaGemdos;
    dtas_[useidx].dta_attrib = (char)attrib;
    // Emplacement neuf consommé, la recherche dût-elle échouer : l'avancer seulement après
    // un succès ([D] Hatari GemDOS_SFirst @ f0736b24) laissait l'emplacement d'un Fsfirst
    // raté, encore lié à SA DTA, au prochain Fsfirst d'une AUTRE DTA — et un Fsnext sur la
    // première rendait les fichiers de la seconde. Le TOS garde la recherche dans la DTA
    // elle-même, marquée « non initialisée » avant la recherche ([C] EmuTOS fsdir.c
    // xsfirst @ 5679730f) : sur la première, Fsnext n'a plus rien à rendre (ENMFIL).
    if (useidx == dtaIndex_ && ++dtaIndex_ >= dtas_.size()) {
        if ((int)dtas_.size() < DTA_CACHE_MAX) dtas_.resize(dtas_.size() + DTA_CACHE_INC);
        else dtaIndex_ = 0;
    }

    if (isVolumeLabel(attrib)) {
        std::string vol = "EMULATED.001"; vol[11] = (char)('0' + drive);
        for (int i = 0; i < TOS_NAMELEN; i++)
            writeByte(dtaGemdos + 30 + i, (uint8_t)(i < (int)vol.size() ? vol[i] : 0));
        writeByte(dtaGemdos + 21, FA_VOLUME);
        setD0(cpu_, GEMDOS_EOK);
        return true;
    }

    // « SUBD\ » : un dossier et aucun nom à y chercher, EFILNF. [C] TOS 1.04, 2.06 et EmuTOS
    // exécutés (banc A/B, $15D) ; on rendait SUBD lui-même.
    if (!name.empty() && (name.back() == '\\' || name.back() == '/') && dirExists(host)) {
        setD0(cpu_, GEMDOS_EFILNF); return true;
    }

    // Dossier + masque : sépare le dossier hôte du masque de fichiers — SANS jamais
    // remonter au-dessus de la racine du lecteur (port de fsfirst_dirname,
    // [D] gemdos.c:493-524 @ f0736b24). Fsfirst("C:\") donne host == hdEmuDir sans composant final :
    // l'ancien rfind() scannait le dossier hôte PARENT du montage (sortie du bac à
    // sable + entrée DTA fantôme au nom du dossier partagé) au lieu de scanner la
    // racine avec un masque immatchable → EFILNF, comme Hatari/TOS.
    std::string dirPath = host;
    {
        for (char& c : dirPath) if (c == '\\') c = PATHSEP;
        const size_t rootLen = emudrives_[drive - 2].hdEmuDir.size();
        if (dirPath.size() > rootLen) {
            size_t sep = dirPath.rfind(PATHSEP);
            if (sep == std::string::npos) dirPath.clear();
            else dirPath.resize(sep > rootLen ? sep : rootLen);
        } // sinon : racine nue — on la scanne elle-même (masque = son nom → EFILNF)
    }
    dtas_[useidx].path = dirPath;

    neost::u8::Dir dir(dirPath);
    if (!dir) { setD0(cpu_, GEMDOS_EPTHNF); return true; }

    std::string mask = baseName(host.c_str());
    std::vector<std::string> all;
    // Noms du disque tels quels (ceux que stat et fopen retrouveront) ; la recomposition
    // NFD → NFC (≙ [D] gemdos.c:3182 @ f0736b24) ne sert qu'à comparer au masque, comme dans
    // matchHostDirEntry.
    while (const char* entry = dir.next()) all.push_back(entry);
    std::sort(all.begin(), all.end());

    // fsfirst_dirname / GemDOS_SFirst : seuls les sous-dossiers possèdent
    // « . » et « .. ». Les deux chemins sont déjà physiques et bornés au montage.
    const bool subdir = dirPath != emudrives_[drive - 2].hdEmuDir;

    // Nom 8.3 de chaque entrée, alias compris : le masque se compare au nom que le
    // programme verra (« LONGFI~1.TXT »), et toujours au nom hôte comme avant.
    const auto names = atariNames(dirPath);
    auto atariOf = [&](const std::string& dn) {
        for (const auto& n : names) if (n.first == dn) return n.second;
        return host2atari(neost::hostpath::precomposeUtf8(dn));
    };
    dtas_[useidx].centry = 0;
    dtas_[useidx].found.clear();
    dtas_[useidx].atari.clear();
    for (auto& dn : all) {
        const std::string an = atariOf(dn);
        if (fsfirst_match(mask.c_str(), neost::hostpath::precomposeUtf8(dn).c_str(), subdir)
            || (dn[0] != '.' && fsfirst_match(mask.c_str(), an.c_str(), subdir))) {
            dtas_[useidx].found.push_back(dn);
            dtas_[useidx].atari.push_back(an);
        }
    }

    if (dtas_[useidx].found.empty()) { setD0(cpu_, GEMDOS_EFILNF); return true; }

    gemSNext(false);
    // Tous les noms écartés par leurs attributs (fichier système, masque 0) : pour
    // Fsfirst c'est « aucun fichier » (EFILNF), pas « plus de fichier » (ENMFIL).
    // [B] GEMDOS Reference Manual (Atari, 7 mars 1990), p. PDF 37 et 38.
    // [C] TOS 1.04, 2.06 et EmuTOS exécutés (banc A/B, Fattrib système puis Fsfirst).
    if ((int32_t)reg(0) == GEMDOS_ENMFIL) setD0(cpu_, GEMDOS_EFILNF);
    return true;
}

bool GemdosHd::gemRename(uint32_t p) {
    std::string oldName, newName;
    if (!getString(readLong(p + 2), oldName) || oldName.empty() ||
        !getString(readLong(p + 6), newName) || newName.empty()) return false;
    int newDrive = fileName2HardDriveID(newName);
    int oldDrive = fileName2HardDriveID(oldName);
    if (newDrive == -1 && oldDrive == -1) return false;
    if (findDriveNumber(oldName) != findDriveNumber(newName)) {
        // Deux lecteurs différents : ENSAME (−48), jamais de copie. [B] GEMDOS Reference Manual
        // (Atari, 7 mars 1990), p. PDF 38, Frename. [C] EmuTOS fsdir.c
        // xrename @ 5679730f (dmd1 != dmd2), après les contrôles de la source. Vaut aussi
        // entre deux lecteurs hôtes d'un même système de fichiers, où rename() aurait
        // réussi, et entre un lecteur hôte et un lecteur du TOS (qui ne voyait pas C:).
        // [D] Hatari rend l'errno de rename (EXDEV → ERROR, gemdos.c:3307 @ 36a8acf0) ou laisse le TOS : écart voulu.
        if (newDrive != -1 && romIsEmuTos()) {          // EmuTOS : destination d'abord
            std::string newHost; createHostFileName(newDrive, newName, newHost);
            if (neost::u8::access(newHost.c_str(), F_OK) == 0) { setD0(cpu_, GEMDOS_EACCDN); return true; }
        }
        if (oldDrive != -1) {
            std::string oldHost; createHostFileName(oldDrive, oldName, oldHost);
            if (neost::u8::access(oldHost.c_str(), F_OK) != 0) {
                setD0(cpu_, filePathMissing(oldHost) ? GEMDOS_EPTHNF : GEMDOS_EFILNF); return true;
            }
            if (hostFileReadOnly(oldHost)) { setD0(cpu_, GEMDOS_EACCDN); return true; }
        }
        setD0(cpu_, GEMDOS_ENSAME);
        return true;
    }
    if (writeProtect_) { setD0(cpu_, GEMDOS_EWRPRO); return true; }
    std::string newHost, oldHost;
    createHostFileName(newDrive, newName, newHost);
    createHostFileName(oldDrive, oldName, oldHost);
    // [B] Destination existante → EACCDN (même manuel, p. PDF 38). Il annonce EPTHNF pour une source
    // absente ; les ROM exécutées rendent EFILNF (ci-dessous), et elles priment.
    // EmuTOS teste la DESTINATION d'abord : existante → EACCDN, même si la source
    // manque ([C] EmuTOS fsdir.c xrename @ 5679730f ; exécuté). Atari TOS rend alors
    // EFILNF (TOS 1.04, 2.06 exécutés, banc A/B).
    if (romIsEmuTos() && (neost::u8::access(newHost.c_str(), F_OK) == 0 || jokerTaken(newName, newHost))) {
        setD0(cpu_, GEMDOS_EACCDN); return true;
    }
    // Source en lecture seule : EACCDN, comme Fdelete (même source [C]).
    if (hostFileReadOnly(oldHost)) { setD0(cpu_, GEMDOS_EACCDN); return true; }
    const bool sourceExists = neost::u8::access(oldHost.c_str(), F_OK) == 0;
    if (sourceExists && (neost::u8::access(newHost.c_str(), F_OK) == 0 || jokerTaken(newName, newHost)))
        setD0(cpu_, GEMDOS_EACCDN);
    else if (sourceExists && filePathMissing(newHost))
        setD0(cpu_, GEMDOS_EPTHNF);   // [C] TOS 1.04, 2.06 et EmuTOS (banc A/B, $162)
    else {
        struct stat src {};
        const bool isDir = neost::u8::stat(oldHost.c_str(), &src) == 0 && S_ISDIR(src.st_mode);
        const uint8_t bits = isDir ? 0 : extraAttrOf(oldHost);   // avant que la source disparaisse
        const ParentDirTime keepOld(oldHost, !hostTime_), keepNew(newHost, !hostTime_);
        if (neost::u8::rename(oldHost.c_str(), newHost.c_str()) == 0) {
            journalRename(oldHost, newHost);
            content_.replacedAll();
            renameHostEntry(oldHost, newHost, bits, isDir);
            setD0(cpu_, GEMDOS_EOK);
        } else {
            setD0(cpu_, errno2gemdos(errno, false));
        }
    }
    return true;
}

bool GemdosHd::gemGSDToF(uint32_t p) {
    uint32_t buffer = readLong(p);
    int handle = readWord(p + 4);
    int flag = readWord(p + 6);
    if ((handle = getValidFileHandle(handle)) < 0) return false;
    if (fileHandles_[handle].deleted) { setD0(cpu_, GEMDOS_EINTRN); return true; }   // [F] cf. gemRead

    if (flag == 1) {
        if (writeProtect_) { setD0(cpu_, GEMDOS_EWRPRO); return true; }
        uint16_t tw = readWord(buffer), dw = readWord(buffer + 2);
        if (hostTime_) { setD0(cpu_, GEMDOS_EOK); return true; }
        struct stat fs; struct utimbuf tb;
        const GemdosContent::GuestEdit edit(content_, fileHandles_[handle].actualName);
        fflush(fileHandles_[handle].fp);
        tb.modtime = tos2Time(tw, dw);
        if (neost::u8::stat(fileHandles_[handle].actualName.c_str(), &fs) != 0) { setD0(cpu_, GEMDOS_EACCDN); return true; }
        tb.actime = fs.st_atime;
        journalTouch(fileHandles_[handle].actualName);
        if (neost::u8::utime(fileHandles_[handle].actualName.c_str(), &tb) == 0) {
            // Retenue jusqu'à la fermeture, où closeFileHandle la repose : un Fwrite
            // postérieur ne doit pas l'effacer (cf. FileHandle::datime).
            fileHandles_[handle].datimeSet = true;
            fileHandles_[handle].datime[0] = tw;
            fileHandles_[handle].datime[1] = dw;
            setD0(cpu_, GEMDOS_EOK);
        } else {
            setD0(cpu_, GEMDOS_EACCDN);
        }
        return true;
    }

    struct stat fs;
    if (neost::u8::stat(fileHandles_[handle].actualName.c_str(), &fs) == 0) {
        uint16_t tw, dw; dateTime2Tos(fs.st_mtime, tw, dw);
        if (fileHandles_[handle].datimeSet) { tw = fileHandles_[handle].datime[0]; dw = fileHandles_[handle].datime[1]; }
        if (checkArea(buffer, 4, false)) {
            flushCache();
            writeWord(buffer, tw);
            writeWord(buffer + 2, dw);
            setD0(cpu_, GEMDOS_EOK);
        } else {
            setD0(cpu_, GEMDOS_ERANGE);
        }
    } else {
        setD0(cpu_, GEMDOS_ERROR);
    }
    return true;
}

// -----------------------------------------------------------------------------
//  Terminaison de programme : ferme les handles restants (GemDOS_TerminateClose)
// -----------------------------------------------------------------------------
void GemdosHd::terminateClose() {
    uint32_t current = readLong(actPd_);
    for (int i = 0; i < MAX_FILE_HANDLES; i++)
        if (fileHandles_[i].basepage == current && fileHandles_[i].used) {
            closeFileHandle(i);
        }
    // Dossiers courants et redirections du processus : rendus avec lui ([C] EmuTOS
    // proc.c ixterm).
    forgetProcess(current);
}
bool GemdosHd::gemPterm0(uint32_t)   { terminateClose(); return false; }
bool GemdosHd::gemPterm(uint32_t)    { terminateClose(); return false; }
bool GemdosHd::gemPtermres(uint32_t) { terminateClose(); return false; }

// -----------------------------------------------------------------------------
//  Pexec (GemDOS_Pexec + GemDOS_PexecBpCreated + GemDOS_LoadAndReloc)
// -----------------------------------------------------------------------------
int GemdosHd::gemPexec(uint32_t p) {
    uint16_t mode = readWord(p);
    uint32_t prgname = readLong(p + 2);
    uint32_t cmdline = readLong(p + 6);
    uint32_t env = readLong(p + 10);

    if (mode != 0 && mode != 3) return false;   // on n'intercepte que les modes « load »

    std::string name;
    if (!getString(prgname, name)) return false;
    int drive = fileName2HardDriveID(name);
    if (drive == -1) return false;

    std::string host; createHostFileName(drive, name, host);
    FILE* fh = neost::u8::fopenShared(host.c_str(), "rb");
    if (!fh) { setD0(cpu_, GEMDOS_EFILNF); return true; }
    uint8_t prgh[28];
    size_t len = fread(prgh, 1, sizeof(prgh), fh);
    fclose(fh);
    if (len != sizeof(prgh) || prgh[0] != 0x60 || prgh[1] != 0x1a ||
        (prgh[2] & 0x80) || (prgh[6] & 0x80) || (prgh[10] & 0x80)) {
        setD0(cpu_, GEMDOS_EPLFMT); return true;
    }

    // Prépare la pile pour appeler « create basepage » (Pexec 5/7).
    uint32_t a7 = reg(15) - 16;
    setAreg(7, a7);
    flushCache();
    writeWord(a7, 0x4b);
    writeWord(a7 + 2, bus_.tosVersion >= 0x200 ? 7 : 5);
    writeLong(a7 + 4, (uint32_t)(prgh[22] << 24 | prgh[23] << 16 | prgh[24] << 8 | prgh[25]));
    writeLong(a7 + 8, cmdline);
    writeLong(a7 + 12, env);
    savedPexecParams_ = p;
    return -1;
}

int GemdosHd::loadAndReloc(const std::string& prgName, uint32_t baseaddr, bool fullBpSetup) {
    FILE* fp = neost::u8::fopenShared(prgName.c_str(), "rb");
    if (!fp) return GEMDOS_EFILNF;
    fseek(fp, 0, SEEK_END);
    long fileSize = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (fileSize < 30) { fclose(fp); return GEMDOS_EPLFMT; }
    std::vector<uint8_t> prg(fileSize);
    if ((long)fread(prg.data(), 1, fileSize, fp) != fileSize) { fclose(fp); return GEMDOS_EPLFMT; }
    fclose(fp);
    if (prg[0] != 0x60 || prg[1] != 0x1a) return GEMDOS_EPLFMT;

    auto be32 = [&](int o) {
        return (uint32_t)((prg[o] << 24) | (prg[o + 1] << 16) | (prg[o + 2] << 8) | prg[o + 3]);
    };
    uint32_t nText = be32(2), nData = be32(6), nBss = be32(10), nSym = be32(14);

    // En-tête PRG mensonger : la copie texte+données lit prg[28 .. 28+nText+nData[,
    // il faut donc que tout tienne dans le fichier. Calcul en 64 bits : nText+nData
    // peuvent approcher 2^32 et la somme déborderait en 32 bits.
    if ((uint64_t)28 + nText + nData > prg.size()) return GEMDOS_EPLFMT;

    const bool fastRam = bus_.wide32() && baseaddr >= Bus::kTtRamBase;
    const uint32_t bankEnd = fastRam ? Bus::kTtRamBase + uint32_t(bus_.ttRam.size()) : uint32_t(bus_.ram.size());
    // Pexec(7) a déjà alloué la basepage et son bloc. Maddalt peut
    // déclarer une banque sans que TOS 4 renseigne la variable _ramtop.
    const uint32_t osLimit = fastRam && !fullBpSetup ? readLong(baseaddr + 4)
                                                    : readLong(fastRam ? 0x5a4 : 0x436);
    const uint32_t memtop = std::min(bankEnd, osLimit);
    // Même précaution : la somme peut déborder en uint32_t et passer le test à tort.
    if ((uint64_t)baseaddr + 0x100 + nText + nData + nBss > memtop) return GEMDOS_ENSMEM;

    flushCache();
    // Texte + données → baseaddr+0x100
    for (uint32_t i = 0; i < nText + nData; i++) writeByte(baseaddr + 0x100 + i, prg[28 + i]);
    // BSS effacé
    for (uint32_t i = 0; i < nBss; i++) writeByte(baseaddr + 0x100 + nText + nData + i, 0);

    // Basepage
    writeLong(baseaddr + 8,  baseaddr + 0x100);                      // p_tbase
    writeLong(baseaddr + 12, nText);                                 // p_tlen
    writeLong(baseaddr + 16, baseaddr + 0x100 + nText);             // p_dbase
    writeLong(baseaddr + 20, nData);                                 // p_dlen
    writeLong(baseaddr + 24, baseaddr + 0x100 + nText + nData);     // p_bbase
    writeLong(baseaddr + 28, nBss);                                  // p_blen
    if (fullBpSetup) {
        writeLong(baseaddr, baseaddr);
        writeLong(baseaddr + 4, memtop);
        writeLong(baseaddr + 32, baseaddr + 0x80);
        writeLong(baseaddr + 36, baseaddr);
        writeLong(baseaddr + 40, 0);
        writeLong(baseaddr + 44, baseaddr + 40);
    }

    // Si FASTLOAD non posé, efface le tas — version bornée (esprit de
    // STMemory_SafeClear) : si p_hitpa < cur, la soustraction non signée donnait
    // ~4 Go d'écritures (gel). On n'efface que si p_hitpa > cur, sans jamais
    // dépasser la RAM réelle.
    if (!(prg[25] & 1)) {
        uint32_t cur = baseaddr + 0x100 + nText + nData + nBss;   // ≤ memtop (vérifié plus haut)
        uint32_t hitpa = readLong(baseaddr + 4);                  // p_hitpa (fourni par l'invité)
        uint32_t limit = std::min(hitpa, memtop);
        for (uint32_t i = cur; i < limit; i++) writeByte(i, 0);
    }

    if (prg[26] != 0 || prg[27] != 0) return 0;   // pas d'info de relocation

    // Lecture de 4 octets (premier offset de relocation) à relIdx : elle doit
    // tenir dans le fichier (Hatari borne à fileSize-3, off-by-one d'un octet ;
    // ici prg fait exactement fileSize octets → borne stricte).
    // ⚠ Arithmétique en 64 BITS SIGNÉS, et pas en `long`. `nSym` (champ `slen` de
    // l'en-tête, octets 14-17) vient du FICHIER et n'est validé NULLE PART : ni
    // `gemPexec`, qui ne teste que tlen/dlen/blen, ni la borne ci-dessus, qui ne
    // couvre que texte+données. Avec `long` sur 32 bits — MinGW-w64, donc le paquet
    // Windows x64 livré — un `slen ≥ 0x80000000` rendait `(long)nSym` NÉGATIF : le
    // test passait (débordement signé, déjà de l'UB), puis `relIdx += nSym` repassait
    // par `unsigned int` et rendait `relIdx` négatif. `prg[relIdx]` lisait alors
    // ~2 Gio SOUS le tampon, et la table de relocation ainsi « lue » était appliquée
    // à la RAM invitée. Sur LP64 la branche n'était simplement jamais prise : le
    // défaut ne se voyait que sur la plateforme qu'on ne lance jamais à la main.
    // En int64_t, `(int64_t)nSym` est positif pour tout uint32_t et la somme ne peut
    // pas déborder — le test redevient celui qu'il croyait être.
    const int64_t fsz = (int64_t)fileSize;
    int64_t relIdx = (int64_t)(0x1cu + nText + nData);   // ≤ fsz (vérifié plus haut)
    if (relIdx + 4 > fsz) return GEMDOS_EPLFMT;
    if (relIdx + (int64_t)nSym + 4 <= fsz) relIdx += (int64_t)nSym;

    uint32_t relOff = (uint32_t)((prg[relIdx] << 24) | (prg[relIdx + 1] << 16)
                               | (prg[relIdx + 2] << 8) | prg[relIdx + 3]);
    if (relOff == 0) return 0;

    uint32_t cur = baseaddr + 0x100 + relOff;
    writeLong(cur, readLong(cur) + baseaddr + 0x100);
    relIdx += 4;
    while (relIdx < fsz && prg[relIdx]) {
        if (prg[relIdx] == 1) { relOff += 254; relIdx += 1; continue; }
        relOff += prg[relIdx];
        cur = baseaddr + 0x100 + relOff;
        writeLong(cur, readLong(cur) + baseaddr + 0x100);
        relIdx += 1;
    }
    return 0;
}

void GemdosHd::pexecBpCreated() {
    uint16_t sr = getSR();
    sr &= ~SR_OVERFLOW;

    uint16_t mode = readWord(savedPexecParams_);
    uint32_t prgname = readLong(savedPexecParams_ + 2);

    std::string name; getString(prgname, name);
    int drive = fileName2HardDriveID(name);
    uint32_t errcode;
    if (drive >= 2) {
        std::string host; createHostFileName(drive, name, host);
        errcode = loadAndReloc(host, reg(0), false);
    } else {
        errcode = GEMDOS_EDRIVE;
    }

    // Basepage que le TOS vient de créer : tout ce que NeoST tient encore à son adresse
    // appartient à un processus mort sans Pterm vu (cf. reapDead), même hors de portée de
    // la chaîne des parents.
    if (!errcode) {
        const uint32_t born = reg(0);
        forgetProcess(born);
        for (int i = 0; i < MAX_FILE_HANDLES; ++i)
            if (fileHandles_[i].used && fileHandles_[i].basepage == born && !(infFile_ && fileHandles_[backingHandle(i)].fp == infFile_)) {
                closeFileHandle(i);
            }
    }
    if (errcode) {
        setAreg(0, reg(0));            // A0 = basepage (la cartouche rend elle ET son environnement)
        setD0(cpu_, (int32_t)errcode);
        sr &= ~SR_ZERO;
    } else if (mode == 0) {
        flushCache();
        const uint32_t bp = reg(0);
        // L'enfant reçoit l'état du parent À SA NAISSANCE ([C] EmuTOS proc.c
        // init_pd_files @ 5679730f) : dossiers courants et redirections vers l'hôte.
        // Lancé tout de suite (Pexec 6/4 ci-dessous) : vu en marche, même s'il meurt
        // avant son premier appel GEMDOS.
        if (ProcPaths* e = ensureEntry(bp, currentBasepage())) e->ran = true;
        if (bus_.tosVersion < 0x104) {
            // TOS 1.00/1.02 n'ont pas Pexec 6 : Pexec 4 laisse la basepage et
            // l'environnement au PARENT, qui les perdait à chaque lancement (Malloc(-1)
            // baissait de ~9 Ko par Pexec 0 depuis C:, rien depuis A: — TOS 1.00 et 1.02
            // exécutés). Le chargeur du TOS les donne à l'enfant avant de le lancer :
            // Pterm les rend, Ptermres les garde. [C] EmuTOS proc.c PE_GOTHENFREE et
            // set_owner @ 5679730f. Même geste ici, sur les descripteurs du TOS.
            const uint32_t parent = currentBasepage();
            const uint32_t env = readLong(bp + 0x2C);
            const bool okBp  = giveBlockToChild(bp, parent, bp);
            const bool okEnv = giveBlockToChild(env, parent, bp);
            if (trace_ && !(okBp && okEnv))
                neost::log::err("[gemdos] Pexec: TOS memory descriptor not found (bp %d, env %d)\n",
                                okBp, okEnv);
        }
        // Relance un Pexec « just-go » pour démarrer le programme.
        writeWord(savedPexecParams_, bus_.tosVersion >= 0x104 ? 6 : 4);
        writeLong(savedPexecParams_ + 6, bp);
        sr |= SR_OVERFLOW;
    } else {
        // Pexec 3 : même photographie, prise maintenant. Un Dsetpath ou un Fforce du
        // parent avant son Pexec 4 ne la change plus (TOS 1.04, 1.62, 2.06 et EmuTOS
        // exécutés, banc A/B : l'enfant voit le dossier d'avant).
        ensureEntry(reg(0), currentBasepage());
        sr |= SR_ZERO;
    }
    setSR(sr);
}

// Descripteur mémoire du GEMDOS : { m_link, m_start, m_length, m_own }, 16 octets,
// alloués dans la réserve système, sous _membot ([C] EmuTOS bdos/mem.h @ 5679730f ;
// même structure dans TOS 1.0x, dont EmuTOS reprend le BDOS). La liste des blocs
// alloués (mp_mal) vit à une adresse propre à chaque ROM : on cherche donc LE
// descripteur dont m_start est le bloc et m_own le parent — deux pointeurs exacts
// côte à côte, plus une longueur plausible. Un seul candidat est exigé : au moindre
// doute, on ne touche à rien (comportement d'avant, bloc laissé au parent).
bool GemdosHd::giveBlockToChild(uint32_t start, uint32_t parent, uint32_t child) {
    if (!start || !parent) return false;
    const uint32_t membot = readLong(0x432);
    const uint32_t ramTop = (uint32_t)bus_.ram.size();
    if (membot <= 0x800 || membot > ramTop) return false;
    uint32_t found = 0; int hits = 0;
    for (uint32_t a = 0x800; a + 16 <= membot; a += 2) {
        if (readLong(a + 4) != start || readLong(a + 12) != parent) continue;
        const uint32_t len = readLong(a + 8);
        if (len == 0 || start + len > ramTop || len > ramTop) continue;
        found = a; ++hits;
    }
    if (hits != 1) return false;
    writeLong(found + 12, child);
    return true;
}

// -----------------------------------------------------------------------------
//  Autostart : INF virtuel (port de Hatari inffile.c, sans la surcharge #E)
// -----------------------------------------------------------------------------
// INF par défaut de chaque famille de TOS, recopiés d'inffile.c (les espaces de
// fin de ligne comptent pour l'analyseur du TOS). TOS 1.04 ne marche qu'avec SON
// format (plantage au retour du programme lancé avec un INF plus récent).
static const char kEmudeskInf[] =
"#R 01\r\n"
"#E 1A E0 FF 00 60\r\n"
"#W 00 00 02 08 26 0C 00 @\r\n"
"#W 00 00 02 0A 26 0C 00 @\r\n"
"#W 00 00 02 0D 26 0C 00 @\r\n"
"#W 00 00 00 00 28 17 00 @\r\n"
"#W 00 00 00 00 28 17 00 @\r\n"
"#W 00 00 00 00 28 17 00 @\r\n"
"#M 00 00 01 FF A DISK A@ @\r\n"
"#M 01 00 01 FF B DISK B@ @\r\n"
"#M 02 00 00 FF C DISK C@ @\r\n"
"#F FF 07 @ *.*@ 000 @\r\n"
"#N FF 07 @ *.*@ 000 @\r\n"
"#D FF 02 @ *.*@\r\n"
"#Y 06 FF *.GTP@ @ 000 @\r\n"
"#G 06 FF *.APP@ @ 000 @\r\n"
"#G 06 FF *.PRG@ @ 000 @\r\n"
"#P 06 FF *.TTP@ @ 000 @\r\n"
"#F 06 FF *.TOS@ @ 000 @\r\n"
"#T 00 03 03 FF   TRASH@ @\r\n"
"#O 03 03 04 FF   PRINTER@ @\r\n";

static const char kDesktopInf[] =
"#a000000\r\n"
"#b000000\r\n"
"#c7770007000600070055200505552220770557075055507703111103\r\n"
"#d                                             \r\n"
"#E 18 11 \r\n"
"#W 00 00 02 0B 26 09 00 @\r\n"
"#W 00 00 0A 0F 1A 09 00 @\r\n"
"#W 00 00 0E 01 1A 09 00 @\r\n"
"#M 00 00 00 FF A FLOPPY DISK@ @ \r\n"
"#M 01 00 00 FF B FLOPPY DISK@ @ \r\n"
"#M 02 00 00 FF C HARD DISK@ @ \r\n"
"#T 00 03 02 FF   TRASH@ @ \r\n"
"#F FF 04   @ *.*@ \r\n"
"#D FF 01   @ *.*@ \r\n"
"#G 03 FF   *.APP@ @ \r\n"
"#G 03 FF   *.PRG@ @ \r\n"
"#P 03 FF   *.TTP@ @ \r\n"
"#F 03 04   *.TOS@ @ \r\n"
"\032";

static const char kNewdeskInf[] =
"#a000000\r\n"
"#b000000\r\n"
"#c7770007000600070055200505552220770557075055507703111103\r\n"
"#d                                             \r\n"
"#K 4F 53 4C 00 46 42 43 57 45 58 00 00 00 00 00 00 00 00 00 00 00 00 00 52 00 00 4D 56 50 00 @\r\n"
"#E 18 01 00 06 \r\n"
"#Q 41 40 43 40 43 40 \r\n"
"#W 00 00 02 0B 26 09 00 @\r\n"
"#W 00 00 0A 0F 1A 09 00 @\r\n"
"#W 00 00 0E 01 1A 09 00 @\r\n"
"#W 00 00 04 07 26 0C 00 @\r\n"
"#W 00 00 0C 0B 26 09 00 @\r\n"
"#W 00 00 08 0F 1A 09 00 @\r\n"
"#W 00 00 06 01 1A 09 00 @\r\n"
"#N FF 04 000 @ *.*@ @ \r\n"
"#D FF 01 000 @ *.*@ @ \r\n"
"#G 03 FF 000 *.APP@ @ @ \r\n"
"#G 03 FF 000 *.PRG@ @ @ \r\n"
"#Y 03 FF 000 *.GTP@ @ @ \r\n"
"#P 03 FF 000 *.TTP@ @ @ \r\n"
"#F 03 04 000 *.TOS@ @ @ \r\n"
"#M 00 00 00 FF A FLOPPY DISK@ @ \r\n"
"#M 01 00 00 FF B FLOPPY DISK@ @ \r\n"
"#M 02 00 00 FF C HARD DISK@ @ \r\n"
"#T 00 03 02 FF   TRASH@ @ \r\n";

static const char kTos4deskInf[] =
"#a000000\r\n"
"#b000000\r\n"
"#c7770007000600070055200505552220770557075055507703111103\r\n"
"#d                                             \r\n"
"#K 4F 53 4C 00 46 42 43 57 45 58 00 00 00 00 00 00 00 00 00 00 00 00 00 52 00 00 4D 56 00 00 00 @\r\n"
"#E 18 01 00 06 00 82 00 00 00 00 \r\n"
"#Q 41 70 73 70 7D 70 \r\n"
"#W 00 00 00 07 26 0C 00 @\r\n"
"#W 00 00 02 0B 26 09 00 @\r\n"
"#W 00 00 0A 0F 1A 09 00 @\r\n"
"#W 00 00 0E 01 1A 09 00 @\r\n"
"#W 00 00 04 07 26 0C 00 @\r\n"
"#W 00 00 0C 0B 26 09 00 @\r\n"
"#W 00 00 08 0F 1A 09 00 @\r\n"
"#W 00 00 06 01 1A 09 00 @\r\n"
"#N FF 04 000 @ *.*@ @ \r\n"
"#D FF 01 000 @ *.*@ @ \r\n"
"#G 03 FF 000 *.APP@ @ @ \r\n"
"#G 03 FF 000 *.PRG@ @ @ \r\n"
"#Y 03 FF 000 *.GTP@ @ @ \r\n"
"#P 03 FF 000 *.TTP@ @ @ \r\n"
"#F 03 04 000 *.TOS@ @ @ \r\n"
"#M 00 00 00 FF A FLOPPY DISK@ @ \r\n"
"#M 01 00 00 FF B FLOPPY DISK@ @ \r\n"
"#M 02 00 00 FF C HARD DISK@ @ \r\n"
"#C 00 01 00 FF c CARTRIDGE@ @ \r\n"
"#T 00 03 02 FF   TRASH@ @ \r\n";

// Nom de programme Atari en majuscules (Str_Filename_Host2Atari, sans le
// raccourcissement 8+3 : le nom donné est déjà un nom Atari).
static std::string upperAtari(const std::string& s) {
    std::string out = s;
    for (char& c : out) c = (char)std::toupper((unsigned char)c);
    return out;
}

std::string GemdosHd::normalizeAutoStartProgram(const std::string& name) {
    if (name.empty()) return {};
    std::string prg;
    const char drive = (char)std::toupper((unsigned char)name[0]);
    if (drive >= 'A' && drive <= 'Z' && name.size() > 1 && name[1] == ':') {
        const auto slash = name.rfind('\\');
        if (name.size() < 3 || name[2] != '\\') {
            if (slash != std::string::npos) {          // A:DIR\NAME.PRG refusé
                neost::log::err("[gemdos] autostart path rejected (no '\\' after the drive): %s\n", name.c_str());
                return {};
            }
            prg = upperAtari(name.substr(0, 2)) + "\\" + upperAtari(name.substr(2));
        } else {
            prg = upperAtari(name);
        }
    } else if (name.find('\\') != std::string::npos) {
        neost::log::err("[gemdos] autostart path rejected (path without a drive): %s\n", name.c_str());
        return {};
    } else {
        prg = "C:\\" + upperAtari(name);
    }
    // « @ » termine le champ du #Z. Une fin de ligne le coupe avant la fin du nom.
    if (prg.size() <= 3 || prg.back() == '\\' || prg.find(':', 2) != std::string::npos
        || prg.find_first_of("@/\r\n") != std::string::npos) {
        neost::log::err("[gemdos] autostart path rejected: invalid INF program name\n");
        return {};
    }
    return prg;
}

bool GemdosHd::setAutoStart(const std::string& name) {
    std::string prg = normalizeAutoStartProgram(name);
    if (prg.empty()) return false;
    autoPrg_ = std::move(prg);
    if (!active_) installSystemCart();   // interception GEMDOS sans lecteur (AUTOSTART_INTERCEPT)
    return true;
}

void GemdosHd::clearAutoStart() {
    autoPrg_.clear();
    if (active_ && mountedDirectory_.empty() && !deskResolution_) unmount();
}

bool GemdosHd::setDeskResolution(unsigned resolution) {
    if (resolution < 1 || resolution > 6) return false;
    deskResolution_ = resolution;
    if (!active_) installSystemCart();
    return true;
}

bool GemdosHd::infNameMatches(const std::string& name) const {
    // Hatari compare la chaîne exacte ; EmuTOS la préfixe du lecteur de BOOT, que
    // NeoST ne force pas (_bootdev du TOS) : on compare sans lecteur ni '\' initial.
    auto strip = [](std::string n) {
        if (n.size() >= 2 && n[1] == ':') n.erase(0, 2);
        if (!n.empty() && n[0] == '\\') n.erase(0, 1);
        return upperAtari(n);
    };
    return strip(name) == strip(infName_);
}

bool GemdosHd::closeInfOverride(FILE* fp) {
    if (!(fp && fp == infFile_)) return false;
    // EmuTOS lit l'INF deux fois au démarrage, le TOS d'Atari une fois : au premier
    // Fclose d'EmuTOS on rembobine seulement. Ensuite il disparaît, pour qu'une
    // sauvegarde du bureau par l'utilisateur ne soit pas perdue.
    ++infCloses_;
    const bool emuTos = romIsEmuTos();
    if (emuTos && infCloses_ < 2) { std::fseek(infFile_, 0, SEEK_SET); return true; }
    std::fclose(infFile_);
    infFile_ = nullptr;
    infBytes_.clear();
    infCloses_ = 0;
    return true;
}

void GemdosHd::forgetInfHandles(FILE* inf) {
    for (auto& fh : fileHandles_)
        if (fh.aliasOf >= 0 && fileHandles_[fh.aliasOf].fp == inf) fh = {};
    for (int i = 0; i < MAX_FILE_HANDLES; ++i) {
        if (fileHandles_[i].fp != inf) continue;
        replaceForcedTarget(i, -1);
        fileHandles_[i] = {};
    }
}

void GemdosHd::clearInfOverride() {
    if (infFile_) {                      // pas refermé par le TOS au boot précédent
        // Fermeture INCONDITIONNELLE : closeInfOverride ne fait que rembobiner au premier
        // Fclose d'EmuTOS, et le tmpfile (FILE + descripteur) fuyait à chaque reset.
        forgetInfHandles(infFile_);
        std::fclose(infFile_);
    }
    infFile_ = nullptr;
    infBytes_.clear();
    infCloses_ = 0;
}

// Ligne #E d'un NEWDESK.INF de TOS 4 : « #E 18 03 00 06 00 82 … » ; les 5ᵉ et 6ᵉ valeurs
// portent le mot Vsetmode du bureau. [C] TOS 4.04 : INF de la ROM en $E597DE ; le bureau
// suit ce mot (exécuté sous NeoST, voir docs/FALCON_BRINGUP.md). Les autres valeurs sont
// gardées ; une ligne trop courte est complétée de zéros.
static std::string setDeskOptions(const std::string& inf, std::size_t first,
                                  std::initializer_list<uint8_t> options, uint8_t preserve = 0) {
    size_t pos = 0;
    while (pos < inf.size()) {
        const size_t eol = inf.find_first_of("\r\n", pos);
        const size_t end = eol == std::string::npos ? inf.size() : eol;
        if (end - pos >= 2 && inf[pos] == '#' && inf[pos + 1] == 'E') {
            std::vector<std::string> values;
            size_t i = pos + 2;
            while (i < end) {
                while (i < end && inf[i] == ' ') ++i;
                size_t j = i;
                while (j < end && inf[j] != ' ') ++j;
                if (j > i) values.emplace_back(inf, i, j - i);
                i = j;
            }
            while (values.size() < first + options.size()) values.emplace_back("00");
            for (auto v : options) {
                char hex[3];
                v |= uint8_t(std::strtoul(values[first].c_str(), nullptr, 16)) & preserve;
                std::snprintf(hex, sizeof hex, "%02X", unsigned(v));
                values[first++] = hex;
                preserve = 0;
            }
            std::string line = "#E";
            for (const auto& v : values) line += " " + v;
            line += " ";
            return inf.substr(0, pos) + line + inf.substr(end);
        }
        pos = eol == std::string::npos ? inf.size() : eol + 1;
    }
    return inf;
}

// [D] Hatari inffile.c:808-873 @ 36a8acf0, format de l'INF virtuel selon le TOS.
static std::string setDeskResolution(const std::string& inf, const Bus& bus, bool emuTos, unsigned res) {
    if (bus.machine == MachineType::Falcon) {
        static constexpr uint16_t rgb[] = {0, 0x0082, 0x0089, 0x0188, 0x010A, 0, 0x0103};
        static constexpr uint16_t vga[] = {0, 0x0192, 0x0199, 0x0098, 0x001A, 0, 0x0013};
        static constexpr uint8_t tos4Res[] = {0, 1, 2, 3, 3, 0, 6};
        const bool onVga = bus.falconMonitorType() == Bus::FalconMonitor::Vga;
        const uint16_t mode = (onVga ? vga : rgb)[res];
        if (emuTos) return setDeskOptions(inf, 2, {uint8_t(mode >> 8), uint8_t(mode)});
        const uint8_t legacy = onVga && res == 4 ? 4 : tos4Res[res];
        return setDeskOptions(setDeskOptions(inf, 1, {legacy}), 4, {uint8_t(mode >> 8), uint8_t(mode)});
    }
    static constexpr uint8_t emu[] = {0, 0, 1, 2, 4, 6, 7};
    return emuTos ? setDeskOptions(inf, 2, {0xFF, emu[res]})
                  : setDeskOptions(inf, 1, {uint8_t(res)}, 0xF0);
}

namespace {
// Nom de l'INF du bureau que lit ce TOS (cf. createInfOverride).
const char* deskInfName(bool emuTos, uint16_t tos) {
    if (emuTos) return "EMUDESK.INF";
    if (tos >= 0x400 || (tos >= 0x200 && tos != 0x300)) return "NEWDESK.INF";
    return "DESKTOP.INF";
}
}  // namespace

void GemdosHd::createInfOverride() {
    clearInfOverride();
    const bool startProgram = !autoPrg_.empty() && (!autoFilter_ || autoFilter_(autoPrg_));
    if (!startProgram && !deskResolution_) return;
    const uint16_t tos = bus_.tosVersion;
    const bool emuTos = romIsEmuTos();
    if (!emuTos && tos < 0x0104) {
        neost::log::err("[gemdos] autostart needs TOS 1.04 or later (TOS %X.%02X)\n", tos >> 8, tos & 0xFF);
        return;
    }
    const bool bootC = bootDrive_ == 2 && isDriveEmulated(2);
    infName_ = deskInfName(emuTos, tos);
    const char* contents = emuTos ? kEmudeskInf : tos >= 0x400 ? kTos4deskInf
                         : infName_ == "NEWDESK.INF" ? kNewdeskInf : kDesktopInf;

    // INF de l'utilisateur : sur le C: GEMDOS de boot (get_inf_file d'Hatari), ou, à
    // défaut, à la racine du lecteur GEMDOS du programme lancé, qui sera son lecteur
    // courant, sous TOS 4 seulement (les ST gardent le comportement de Hatari). Ce second
    // cas couvre le Falcon sans pilote de disque dur : le TOS démarre
    // de A: (_bootdev = 0), mais le dossier hôte porte le NEWDESK.INF que la démo attend
    // (Cycedelic Knockout veut un bureau en mode Falcon). Sur le fer, ce même INF serait
    // lu depuis le disque de boot ; ici il sert de base à l'INF virtuel, que le bureau lit
    // quel que soit le lecteur demandé (gemOpen).
    std::string inf;
    int infDrive = bootC ? 2 : -1;
    if (infDrive < 0 && tos >= 0x400 && !emuTos && autoPrg_.size() > 2 && autoPrg_[1] == ':') {
        const int d = std::toupper(static_cast<unsigned char>(autoPrg_[0])) - 'A';
        if (d >= 2 && d < 26 && isDriveEmulated(d)) infDrive = d;
    }
    if (infDrive >= 0) {
        std::string host;
        createHostFileName(infDrive, std::string(1, char('A' + infDrive)) + ":\\" + infName_, host);
        if (FILE* f = neost::u8::fopenShared(host.c_str(), "rb")) {
            char buf[4096]; size_t n;
            while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) inf.append(buf, n);
            std::fclose(f);
            if (!inf.empty())
                neost::log::err("[gemdos] autostart: %c:\\%s of the host folder used as the INF base\n",
                                'A' + infDrive, infName_.c_str());
        }
    }
    if (inf.empty()) {
        // get_builtin_inf : fenêtre du lecteur de boot avant la première ligne #W.
        inf = contents;
        const bool newFmt = tos >= 0x200 && tos != 0x300;
        std::string win = newFmt ? "#W 00 00 00 07 28 10 00 X:\\*.*@\r\n"
                                 : "#W 00 00 00 07 28 10 09 X:\\*.*@\r\n";
        char letter = 0;
        if (bootC) letter = 'C';
        else if (floppyProvider_ && floppyProvider_()) letter = 'A';
        if (letter) {
            win[win.find('X')] = letter;
            inf.insert(inf.find("#W"), win);
        }
    }

    // Falcon sous TOS 4 : #E de l'INF intégré recopié tel quel, bureau en ST basse ($0082).
    // C'est ce que fait TOS 4.04 sans NEWDESK.INF ([C] INF de la ROM en $E597DE,
    // « #E 18 03 00 06 00 82 » ; exécuté : NVRAM à 640 × 480 sur VGA ou 640 × 400 sur RGB →
    // bureau en ST basse, bit PAL du mode courant gardé). Le mode de démarrage de la NVRAM
    // n'y entre pas (il l'avait fait du 2026-12-04, 1ee68297, à tort). Un programme GEM qui
    // exige 640 points (EPlay 1.69) part, comme sur le fer, d'un NEWDESK.INF qui le demande.
    // 2ᵉ valeur : 01 chez Hatari (repris), 03 dans la ROM. Chiffre haut : blitter ; chiffre bas : ancien
    // numéro de résolution, 1 = ST basse, 3 = ST haute (T. Hopper, Desktop Survival Kit, DOIT 1994).
    // [C] TOS 4.04 exécuté avec l'une et l'autre : même bureau, les 5ᵉ et 6ᵉ valeurs l'emportent.

    // --desk-mode (TOS 4, hors EmuTOS) : mot Vsetmode posé aux 5ᵉ et 6ᵉ valeurs de #E, celles
    // que le bureau de TOS 4.04 suit (setDeskMode, plus haut).
    if (deskMode_ >= 0 && tos >= 0x400 && !emuTos)
        inf = setDeskOptions(inf, 4, {uint8_t(deskMode_ >> 8), uint8_t(deskMode_)});
    if (deskResolution_) inf = ::setDeskResolution(inf, bus_, emuTos, deskResolution_);

    // write_inf_file : première ligne #Z remplacée (les suivantes sautées), ou
    // insérée juste avant #E ; #E recopiée telle quelle.
    const std::string ext = autoPrg_.size() > 4 ? autoPrg_.substr(autoPrg_.size() - 4) : autoPrg_;
    const std::string zline = std::string(ext == ".TTP" || ext == ".TOS" ? "#Z 00 " : "#Z 01 ")
                            + autoPrg_ + "@ \r\n";
    std::string out;
    bool wroteZ = false, sawE = false;
    size_t pos = 0;
    while (pos < inf.size()) {
        size_t eol = inf.find_first_of("\r\n", pos);
        size_t next = eol == std::string::npos ? inf.size() : eol + 1;
        if (eol != std::string::npos && next < inf.size() && (inf[next] == '\r' || inf[next] == '\n')) ++next;
        const bool tag = inf[pos] == '#' && pos + 1 < inf.size();
        if (startProgram && !sawE && tag && inf[pos + 1] == 'Z') {
            if (!wroteZ) { out += zline; wroteZ = true; }
        } else {
            std::string line(inf, pos, next - pos);
            if (!sawE && tag && inf[pos + 1] == 'E') {
                if (startProgram && !wroteZ) { out += zline; wroteZ = true; }
                sawE = true;
            }
            out += line;
        }
        pos = next;
    }
    if (!sawE) {
        neost::log::err("[gemdos] %s is not a valid INF file (no #E line): autostart impossible\n", infName_.c_str());
        return;
    }
    // Contenu ENTIER. Hatari garde size = sizeof(INF intégré) après que
    // get_builtin_inf y a inséré la ligne de fenêtre : write_inf_file (size-offset-1)
    // en tronque alors la fin d'autant (défaut d'Hatari, non reproduit).
    infFile_ = std::tmpfile();
    if (!infFile_ || std::fwrite(out.data(), 1, out.size(), infFile_) != out.size()
        || std::fseek(infFile_, 0, SEEK_SET) != 0) {
        if (infFile_) std::fclose(infFile_);
        infFile_ = nullptr;
        neost::log::err("[gemdos] cannot create the virtual %s\n", infName_.c_str());
        return;
    }
    infBytes_ = std::move(out);
    neost::log::err("[gemdos] autostart: virtual %s prepared for %s\n", infName_.c_str(), autoPrg_.c_str());
}

void GemdosHd::setConsoleSink(std::function<void(const std::string&)> sink) {
    consoleSink_ = std::move(sink);
    if (consoleSink_) cpu_.setTrapObserver([this](uint16_t vector) { if (vector == 32 + 13) captureBios(); });
    else cpu_.setTrapObserver(nullptr);
}

bool GemdosHd::inRom(uint32_t pc) const {
    const uint32_t a = bus_.normalizeAddress(pc);
    return a >= bus_.romBase && a < bus_.romBase + bus_.romWindowSize();
}

// Bconout(dev, c) : 2 = CON, 5 = écran brut. À l'entrée du trap, A7 pointe sur
// l'opcode empilé par l'appelant (pile user ou super, celle qui est active).
void GemdosHd::captureBios() {
    if (inRom(cpu_.pc())) return;
    uint32_t sp = reg(15);
    uint16_t dev = readWord(sp + 2);
    if (readWord(sp) == 3 && (dev == 2 || dev == 5))
        consoleSink_(std::string(1, (char)(readWord(sp + 4) & 0xff)));
}

void GemdosHd::captureConsole(uint16_t call, uint32_t params) {
    if (inRom(callingPC_)) return;
    // Sortie standard redirigée par le TOS (Fforce vers un fichier qu'IL gère) : la
    // table p_devx de la basepage ($30, un octet par handle standard) passe de $FF
    // (CON) au numéro du fichier — relevé sous EmuTOS, TOS 1.04 et 2.06. Cconout et
    // Cconws suivent alors Fwrite(1) dans le fichier. Limite : un Fforce(1, h) avec h
    // issu de Fdup(1) ramène l'écran mais garde h ≥ 0 — texte perdu, donc échec visible.
    const uint32_t bp = readLong(actPd_);
    if (checkArea(bp + 0x31, 1, false) && (int8_t)readByte(bp + 0x31) >= 0) return;
    // Redirigée vers un fichier HÔTE : le TOS n'en sait rien (p_devx inchangé) et
    // affiche toujours Cconout/Cconws, seul Fwrite(1) part dans le fichier. Même test
    // que getValidFileHandle.
    const bool hostRedirected = forcedHandle(1) >= 0;
    std::string text;
    if (call == 0x02) {                                      // Cconout(c)
        text.push_back((char)(readWord(params) & 0xff));
    } else if (call == 0x09) {                               // Cconws(str)
        getString(readLong(params), text);
    } else if (call == 0x40 && readWord(params) == 1 && !hostRedirected) {  // Fwrite(1, n, buf)
        uint32_t n = readLong(params + 2), buf = readLong(params + 6);
        for (uint32_t i = 0; i < n && i < 0x10000 && checkArea(buf + i, 1, true); i++)
            text.push_back((char)readByte(buf + i));
    }
    if (!text.empty()) consoleSink_(text);
}

// -----------------------------------------------------------------------------
//  Dispatch GEMDOS (GemDOS_Trap) + interception d'opcode (OpCode_*)
// -----------------------------------------------------------------------------
int GemdosHd::trap() {
    uint16_t sr = getSR();
    uint16_t callingSReg = readWord(reg(15));            // SR empilé par le trap
    callingPC_ = readLong(reg(15) + 2);
    uint32_t params;
    if (!(callingSReg & SR_SUPERMODE)) params = getUSP();          // appelant en mode user
    else params = reg(15) + (machineHas68030(bus_.machine) ? 8 : 6); // mot format/vecteur sur 68030

    uint16_t call = readWord(params);
    params += 2;
    reapDead();                      // avant tout : redirections et fichiers des morts
    // Observation (--console-log) : hors carte de chaleur, sinon la carte dépendrait
    // de l'option. Les lectures du pilote lui-même restent notées (Master/hôte).
    if (consoleSink_) { Bus::HeatPause pause(bus_); captureConsole(call, params); }

    // Trace (NEOST_GEMDOS_TRACE) des appels « fichier » (≥ Dfree) : nom de l'appel, handle
    // quand l'appel en prend un, puis QUI l'a traité et D0 — c'est ce qui manquait à un
    // client (TOS File Cmd, 2026-09-23) pour comprendre un Fclose répondant EIHNDL :
    // lecteur hôte, ou TOS parce que getValidFileHandle a refusé le handle ?
    const bool traced = trace_ && call >= 0x36;
    if (traced) {
        int handle = -1;
        switch (call) {
        case 0x3e: case 0x3f: case 0x40: handle = readWord(params);     break;  // Fclose/Fread/Fwrite
        case 0x42: case 0x57:            handle = readWord(params + 4); break;  // Fseek/Fdatime
        case 0x46:                       handle = readWord(params + 2); break;  // Fforce (nh)
        default: break;
        }
        if (handle >= 0)
            neost::log::err("[gemdos] call 0x%02X %s handle=%d at PC $%06X\n",
                            call, gemdosCallName(call), handle, callingPC_);
        else
            neost::log::err("[gemdos] call 0x%02X %s at PC $%06X\n",
                            call, gemdosCallName(call), callingPC_);
    }

    sr &= ~SR_OVERFLOW;

    int finished = false;
    switch (call) {
    case 0x00: finished = gemPterm0(params); break;
    case 0x0e: finished = gemSetDrv(params); break;
    case 0x31: finished = gemPtermres(params); break;
    case 0x36: finished = gemDFree(params); break;
    case 0x39: finished = gemMkDir(params); break;
    case 0x3a: finished = gemRmDir(params); break;
    case 0x3b: finished = gemChDir(params); break;
    case 0x3c: finished = gemCreate(params); break;
    case 0x3d: finished = gemOpen(params); break;
    case 0x3e: finished = gemClose(params); break;
    case 0x3f: finished = gemRead(params); break;
    case 0x40: finished = gemWrite(params); break;
    case 0x41: finished = gemFDelete(params); break;
    case 0x42: finished = gemLSeek(params); break;
    case 0x43: finished = gemFattrib(params); break;
    case 0x45: finished = gemDup(params); break;
    case 0x46:
        finished = gemForce(params);
        if (finished == -1) { sr |= SR_OVERFLOW; finished = true; }   // sonde : cf. gemForce
        break;
    case 0x47: finished = gemGetDir(params); break;
    case 0x4b:
        finished = gemPexec(params);
        if (finished == -1) { sr |= SR_OVERFLOW; finished = true; }
        break;
    case 0x4c: finished = gemPterm(params); break;
    case 0x4e: finished = gemSFirst(params); break;
    case 0x4f: finished = gemSNext(true); break;
    case 0x56: finished = gemRename(params); break;
    case 0x57: finished = gemGSDToF(params); break;
    default: break;   // tout le reste → TOS
    }

    if (traced) {
        if (finished) {
            const int32_t d0 = (int32_t)reg(0);
            neost::log::err("[gemdos]   -> host d0=%d%s\n", d0, gemdosErrorName(d0));
        } else {
            neost::log::err("[gemdos]   -> TOS\n");   // D0 n'est connu qu'au retour de TOS
        }
    }

    if (finished) sr |= SR_ZERO;
    else sr &= ~SR_ZERO;
    setSR(sr);
    return finished;
}

void GemdosHd::boot() {
    initGemdos_ = true;

    if (!active_) return;

    // Lecteur de boot réel (variable système _bootdev à $446).
    int bd = (int)readWord(0x446);
    if (bd >= 0 && bd < 26) { bootDrive_ = bd; currentDrive_ = (uint16_t)bd; }

    // act_pd = pointeur vers le pointeur de basepage courant (osheader + 0x28).
    if (bus_.tosVersion == 0x100) {
        actPd_ = ((readWord(/*TosAddress*/ bus_.romBase + 28) >> 1) == 4) ? 0x873c : 0x602c;
    } else {
        uint32_t osAddress = readLong(0x4f2);
        actPd_ = readLong(osAddress + 0x28);
    }

    // Sauve l'ancien vecteur GEMDOS DANS la cartouche (old_gemdos), puis installe
    // le nouveau ($84 → CART_GEMDOS). old_gemdos vit en ROM cartouche → on écrit
    // directement le tampon cart[] (l'écriture bus y serait perdue/fautive).
    uint32_t oldVec = readLong(0x0084);
    size_t off = CART_OLDGEMDOS - 0xFA0000u;
    if (off + 4 <= bus_.cart.size()) {
        bus_.cart[off + 0] = (uint8_t)(oldVec >> 24);
        bus_.cart[off + 1] = (uint8_t)(oldVec >> 16);
        bus_.cart[off + 2] = (uint8_t)(oldVec >> 8);
        bus_.cart[off + 3] = (uint8_t)(oldVec);
    }
    writeLong(0x0084, CART_GEMDOS);
    if (trace_) neost::log::err("[gemdos] hook installed: (0x84)=$%06X, previous=$%06X, act_pd=$%06X\n",
                                CART_GEMDOS, oldVec, actPd_);
}

void GemdosHd::sysInit() {
    reset(); // résout aussi ACSI monté après le dossier GEMDOS, avant _drvbits
    // Ajoute nos lecteurs au masque _drvbits ($4c2), après ce que TOS a posé.
    connectedDriveMask_ |= readLong(0x4c2);
    writeLong(0x4c2, connectedDriveMask_);
    boot();
    createInfOverride();   // GemDOS_Reset → INF_CreateOverride (après le lecteur de boot)
    if (trace_) neost::log::err("[gemdos] sysInit : _drvbits=$%08X\n", connectedDriveMask_);
}

bool GemdosHd::handleOpcode(uint16_t opcode) {
    switch (opcode) {
    case 0x0008: trap(); break;           // GEMDOS  → dispatch (pose Z/V dans SR)
    case 0x0009:                          // PEXEC   → charge+relocalise
        // … ou 2e phase d'une sonde Fforce acceptée par le TOS (cf. gemForce). La
        // cartouche n'arrive ici qu'avec D0 ≥ 0 : une basepage pour Pexec 5/7, 0 pour
        // Fforce — la sonde est vérifiée deux fois, par la marque et par D0.
        if ((savedPexecParams_ & 0xFF000000u) == FFORCE_PROBE && reg(0) == 0) forceAccepted();
        else pexecBpCreated();
        break;
    case 0x000a: sysInit(); break;        // SYSINIT → hook + masque lecteurs
    default: return false;
    }
    flushCache();
    return true;
}

// Rouvre un fichier tenu par un handle de l'état. Un handle ouvert en écriture le reste
// quand son fichier passe en lecture seule (Fcreate(…, 1), Fattrib) : sur l'hôte il faut le
// droit d'écrire le temps de l'ouverture, rendu aussitôt. Sans cela l'état se sauvait et ne
// se rechargeait jamais. Lecteur protégé (--gemdos-ro) : rien n'y sera écrit, lecture seule.
FILE* GemdosHd::reopenForState(const std::string& host, bool write) {
    FILE* fp = neost::u8::fopenShared(host.c_str(), write ? "rb+" : "rb");
    if (fp || !write || !hostFileReadOnly(host)) return fp;
    if (writeProtect_) return neost::u8::fopenShared(host.c_str(), "rb");
    namespace fs = std::filesystem;
    const GemdosContent::GuestEdit edit(content_, host);
    std::error_code ec;
    const fs::perms before = fs::status(host, ec).permissions();
    if (ec) return nullptr;
    fs::permissions(host, fs::perms::owner_write, fs::perm_options::add, ec);
    if (ec) return nullptr;
    fp = neost::u8::fopenShared(host.c_str(), "rb+");
    fs::permissions(host, before, ec);
    return fp;
}

void GemdosHd::setStatePathBase(const std::string& base) {
    statePathBase_ = base.empty() ? base : physicalCanon(base);
}

// État invité du disque hôte. Le contenu des fichiers ne remonte pas dans le temps : un
// fichier ouvert dont la taille, la date ou le contenu n'est plus celui de la sauvegarde
// interdit la reprise. Seule exception, les écritures faites depuis par l'invité de CETTE
// session (retour arrière, exécution anticipée) : elles gardent taille et date (cf. gemWrite),
// et l'état se reprend avec le contenu nouveau quand la session est passée par celui qu'il
// nomme. Un état d'une autre session, ou un fichier rétabli avec sa date, est refusé. Suivi
// du contenu et coût : io/GemdosContent.hpp. Le module libretro fait, lui, remonter le
// contenu avant la reprise (journal, cf. setHostJournal).
void GemdosHd::serialize(StateArchive& ar) {
    namespace fs = std::filesystem;
    // Racines des lecteurs de l'état → celles du montage courant, quand seul leur emplacement
    // sur l'hôte a changé (même nom de dossier) : un invité du netplay, un autre joueur ou une
    // autre machine montent la copie privée sous LEUR dossier de sauvegardes, et le module
    // 0.7.8 montait le dossier du joueur lui-même. Chaque chemin lu ensuite est rebasé.
    std::vector<std::pair<std::string, std::string>>& rebase = stateRebase_;
    if (ar.loading()) rebase.clear();
    auto text = [&](std::string& value) {
        if (!ar.loading() && !statePathBase_.empty()) {
            std::string written = neost::statePath(value, statePathBase_);
            if (written != value) {
                uint32_t n = uint32_t(written.size());
                ar(n);
                if (n > 4096) { ar.fail("GEMDOS state: path/name too long"); return; }
                ar.raw(written.data(), n);
                return;
            }
        }
        uint32_t n = uint32_t(value.size());
        ar(n);
        if (n > 4096) { ar.fail("GEMDOS state: path/name too long"); return; }
        if (!ar.ok()) return;
        if (ar.loading()) value.resize(n);
        ar.raw(value.data(), n);
        if (value.find('\0') != std::string::npos) ar.fail("GEMDOS state: embedded NUL");
        if (ar.loading())
          for (const auto& [from, to] : rebase)
            if (value.compare(0, from.size(), from) == 0
                && (value.size() == from.size() || value[from.size()] == '/' || value[from.size()] == '\\'
                    || from.back() == '/' || from.back() == '\\')) {
                value = to + value.substr(from.size());
                break;
            }
    };
    auto within = [&](const std::string& path, const std::string& root, bool mustExist = true) {
        std::error_code ec;
        const fs::path resolved = mustExist ? fs::canonical(path, ec) : fs::weakly_canonical(path, ec);
        if (ec) return false;
        const fs::path base = fs::canonical(root, ec);
        if (ec) return false;
        auto p = resolved.begin();
        for (auto r = base.begin(); r != base.end(); ++r, ++p)
            if (p == resolved.end() || *p != *r) return false;
        return true;
    };
    auto allowed = [&](const std::string& path, bool mustExist = true) {
        for (const auto& drive : emudrives_)
            if (drive.used && within(path, drive.hdEmuDir, mustExist)) return true;
        return false;
    };
    // Windows n'écrit la date d'un fichier qu'à la fermeture de ses handles ([B] Microsoft Learn,
    // File Times) : celle d'un fichier ouvert ne prouve rien. L'empreinte du contenu entier,
    // contrôlée plus bas, décide seule.
#ifdef _WIN32
    constexpr bool kStampTells = false;
#else
    constexpr bool kStampTells = true;
#endif
    auto fileInfo = [&](FILE* fp, const std::string& path, int64_t& size, int64_t& stamp) {
        struct stat opened{};
        std::error_code ec;
        const auto time = fs::last_write_time(neost::u8::path(path), ec);
        if (ec || fstat(fileno(fp), &opened) || !S_ISREG(opened.st_mode) || !neost::u8::sameFile(fp, path)) return false;
        size = opened.st_size;
        stamp = int64_t(time.time_since_epoch().count());
        return true;
    };

    // v72 : l'INF virtuel du démarrage automatique (contenu, encore à servir ou non,
    // fermetures comptées). Hors de l'état, sa vie était celle de la SESSION : une
    // trame jouée puis reprise (anticipation, retour en arrière du netplay, rewind) le
    // laissait lu et fermé, et l'état repris avant le Fopen ne démarrait plus le
    // programme — la machine divergeait de celle qui n'avait rien repris (Bombjack sous
    // TOS 1.04, campagne libretro du 2026-12-03). Avant le test du montage : l'INF sert
    // aussi sans lecteur redirigé (interception seule, installSystemCart).
    bool infPending = infFile_ != nullptr;
    std::string infText = infPending ? infBytes_ : std::string();
    int32_t infCloses = infCloses_;
    if (!ar.loading() && infPending)
        for (const auto& fh : fileHandles_)
            if (fh.used && fh.fp == infFile_) {
                ar.fail("GEMDOS state: the desktop is reading the virtual autostart INF; save again after boot");
                return;
            }
    ar(infPending);
    uint32_t infLen = uint32_t(infText.size());
    ar(infLen);
    if (!ar.ok() || infLen > 65536 || (!infPending && infLen)) { ar.fail("GEMDOS state: autostart INF invalid"); return; }
    if (ar.loading()) infText.resize(infLen);
    ar.raw(infText.data(), infLen);
    ar(infCloses);
    ar.check(infCloses >= 0 && infCloses <= 2, "GEMDOS state: autostart INF close count out of range");
    // Appliqué au commit seulement (flux entier validé) : même INF, rembobiné ; sinon
    // recréé, ou retiré si l'état l'avait déjà consommé. Aucun handle de l'état ne le
    // lit (refusé à la sauvegarde) : ceux de la session qui le lisaient sont oubliés.
    auto commitInf = [&] {
        if (infPending && infFile_ && infBytes_ == infText) {
            forgetInfHandles(infFile_);
            std::fseek(infFile_, 0, SEEK_SET);
        } else {
            clearInfOverride();
            if (infPending) {
                // Le nom vient du TOS, pas de l'état : une instance qui n'a pas démarré
                // elle-même (seconde instance, autre session, invité du netplay) ne l'avait
                // pas, et le bureau ne trouvait plus l'INF (programme jamais lancé).
                infName_ = deskInfName(romIsEmuTos(), bus_.tosVersion);
                infFile_ = std::tmpfile();
                if (!infFile_ || std::fwrite(infText.data(), 1, infText.size(), infFile_) != infText.size()
                    || std::fseek(infFile_, 0, SEEK_SET) != 0) {
                    if (infFile_) std::fclose(infFile_);
                    infFile_ = nullptr;
                    neost::log::err("[gemdos] cannot recreate the virtual %s from the state\n", infName_.c_str());
                } else {
                    infBytes_ = std::move(infText);
                }
            }
        }
        infCloses_ = infFile_ ? infCloses : 0;
    };

    bool enabled = active_;
    ar(enabled);
    if (enabled != active_) { ar.fail("GEMDOS state: mount configuration mismatch"); return; }
    if (!enabled || !ar.ok()) {
        if (ar.loading() && ar.ok() && !ar.trial()) commitInf();
        return;
    }
    // Sauvegarde : d'abord les morts sans Pterm (fermés et oubliés comme au prochain appel
    // GEMDOS, cf. reapDead — rien que l'invité puisse voir entre-temps). Leur dossier
    // courant détruit depuis refusait toute sauvegarde jusqu'à la fin de la session.
    if (!ar.loading()) reapDead();
    int drives = nDrives_;
    ar(drives);
    if (drives != nDrives_) { ar.fail("GEMDOS state: drive count mismatch"); return; }
    EmuDrive paths[MAX_HARDDRIVES];
    for (int i = 0; i < MAX_HARDDRIVES; ++i) {
        paths[i] = emudrives_[i];
        auto& d = paths[i];
        ar(d.used);
        if (d.used != emudrives_[i].used) { ar.fail("GEMDOS state: drive mapping mismatch"); return; }
        if (!d.used) continue;
        // Dossier courant détruit depuis par l'invité (Ddelete) ou par l'hôte : sauvé comme
        // la racine du lecteur. La garde stricte reste au chargement (dossier présent).
        if (!ar.loading() && !within(d.fsCurrPath, d.hdEmuDir)) { d.fsCurrPath = d.hdEmuDir; addSlash(d.fsCurrPath); }
        ar(d.driveNumber); text(d.hdEmuDir);
        if (ar.loading() && ar.ok() && d.driveNumber == emudrives_[i].driveNumber && d.hdEmuDir != emudrives_[i].hdEmuDir) {
            // Le nom du dossier MONTÉ : son dernier composant, ou les deux derniers sur un
            // montage partitionné (« JEU/C ») — sinon deux jeux partitionnés se confondaient.
            // Séparateurs des deux formes : l'état peut venir d'un autre système.
            auto tail = [parts = partitioned_ ? 2 : 1](const std::string& p) {
                std::size_t end = p.size();
                while (end > 1 && (p[end - 1] == '/' || p[end - 1] == '\\')) --end;
                std::size_t begin = end;
                for (int k = 0; k < parts; ++k) {
                    if (k && begin-- == 0) return std::string();
                    while (begin > 0 && p[begin - 1] != '/' && p[begin - 1] != '\\') --begin;
                }
                std::string t = p.substr(begin, end - begin);
                std::replace(t.begin(), t.end(), '\\', '/');
                return t;
            };
            const std::string mounted = tail(emudrives_[i].hdEmuDir);
            if (!mounted.empty() && tail(d.hdEmuDir) == mounted) {
                rebase.emplace_back(d.hdEmuDir, emudrives_[i].hdEmuDir);
                d.hdEmuDir = emudrives_[i].hdEmuDir;
            }
        }
        text(d.fsCurrPath);
        if (!ar.ok()) return;
        if (d.driveNumber != emudrives_[i].driveNumber || d.hdEmuDir != emudrives_[i].hdEmuDir
            || !within(d.fsCurrPath, d.hdEmuDir)) {
            ar.fail("GEMDOS state: drive root/current directory unavailable or changed"); return;
        }
    }
    uint16_t drive = currentDrive_;
    uint32_t pd = actPd_, pc = callingPC_, pexec = savedPexecParams_, mask = connectedDriveMask_;
    bool initialized = initGemdos_;
    int boot = bootDrive_;
    ar(drive); ar(pd); ar(pc); ar(pexec); ar(initialized); ar(mask); ar(boot);
    ar.check(drive < 26 && boot >= 0 && boot < 26, "GEMDOS drive out of range");
    ForcedHandle forced[FORCED_HANDLES];
    for (int i = 0; i < FORCED_HANDLES; ++i) {
        forced[i] = forced_[i];
        ar(forced[i].handle); ar(forced[i].basepage);
        ar.check(forced[i].handle >= -1 && forced[i].handle < MAX_FILE_HANDLES,
                 "GEMDOS forced handle out of range");
    }
    FileHandle handles[MAX_FILE_HANDLES];
    using File = std::unique_ptr<FILE, int(*)(FILE*)>;
    std::vector<File> opened;
    for (int i = 0; i < MAX_FILE_HANDLES; ++i) {
        auto& h = handles[i];
        if (!ar.loading()) h = fileHandles_[i];
        // Les états antérieurs encodent libre/ouvert par 0/1. Le type 2
        // conserve un Fdup sans rouvrir son fichier avec un curseur indépendant.
        uint8_t kind = h.aliasOf >= 0 ? 2 : uint8_t(h.used);
        ar(kind);
        if (kind > 2) { ar.fail("GEMDOS handle kind invalid"); return; }
        h.used = kind != 0;
        if (!h.used) continue;
        if (kind == 2) {
            ar(h.aliasOf); ar(h.basepage);
            if (!ar.ok() || h.aliasOf < 0 || h.aliasOf >= MAX_FILE_HANDLES) {
                ar.fail("GEMDOS duplicate handle out of range"); return;
            }
            continue;
        }
        ar(h.readOnly); ar(h.basepage);
        ar(h.datimeSet); ar(h.datime[0]); ar(h.datime[1]); ar(h.written);   // v61
        ar(h.deleted);                                                      // v62
        std::string mode = ar.loading() ? "" : h.mode;
        text(mode); text(h.actualName);
        if (!ar.ok()) return;
        if (h.deleted) {
            // Fichier détruit, handle en attente de son Fclose : plus rien à rouvrir.
            if (mode != "rb" && mode != "rb+" && mode != "wb+") { ar.fail("GEMDOS state: invalid file mode"); return; }
            std::strcpy(h.mode, mode.c_str());
            h.fp = nullptr;
            continue;
        }
        int64_t position = 0, size = 0, stamp = 0;
        uint64_t content = 0;                                               // v73
        if (!ar.loading()) {
            if (h.fp && h.fp == infFile_) {
                ar.fail("GEMDOS state: the desktop is reading the virtual autostart INF; save again after boot");
                return;
            }
            if (!h.fp || fseeko(h.fp, 0, SEEK_CUR)
                || (position = ftello(h.fp)) < 0 || !fileInfo(h.fp, h.actualName, size, stamp)
                || !content_.hash(h.actualName, h.fp, content)) {
                ar.fail("GEMDOS state: cannot inspect open file"); return;
            }
            content_.saw(h.actualName, content);
        }
        ar(position); ar(size); ar(stamp); ar(content);
        if (!ar.ok()) return;
        if ((mode != "rb" && mode != "rb+" && mode != "wb+") || position < 0 || size < 0) {
            ar.fail("GEMDOS state: invalid file mode or position"); return;
        }
        if (!allowed(h.actualName)) {
            neost::log::err("[state] GEMDOS file unavailable or outside mounted roots: %s\n", h.actualName.c_str());
            ar.fail("GEMDOS state: file path rejected"); return;
        }
        std::strcpy(h.mode, mode.c_str());
        if (ar.loading()) {
            // Fcreate utilise wb+ : rejouer ce mode détruirait le fichier !
            File fp(reopenForState(h.actualName, mode != "rb"), fclose);
            int64_t actualSize = 0, actualStamp = 0;
            if (!fp || !fileInfo(fp.get(), h.actualName, actualSize, actualStamp)
                || actualSize != size || (kStampTells && actualStamp != stamp)
                || int64_t(off_t(position)) != position || fseeko(fp.get(), off_t(position), SEEK_SET)) {
                neost::log::err("[state] GEMDOS file missing, changed or inaccessible: %s\n", h.actualName.c_str());
                ar.fail("GEMDOS file restore refused; current session preserved"); return;
            }
            uint64_t actualContent = 0;
            if (!content_.hash(h.actualName, fp.get(), actualContent)) {
                neost::log::err("[state] GEMDOS file cannot be read: %s\n", h.actualName.c_str());
                ar.fail("GEMDOS file restore refused; current session preserved"); return;
            }
            if (actualContent != content) {
                if (!content_.seen(h.actualName, content)) {
                    neost::log::err("[state] GEMDOS file rewritten since the state was saved (same size and date): %s\n",
                                    h.actualName.c_str());
                    ar.fail("GEMDOS file restore refused; current session preserved"); return;
                }
                if (content_.firstNotice(h.actualName))
                    neost::log::err("[state] the program has written to %s since this state: its contents do not go back in time\n",
                                    h.actualName.c_str());
            }
            content_.saw(h.actualName, actualContent);
            h.fp = fp.get();
            opened.push_back(std::move(fp));
        }
    }
    for (const auto& h : handles)
        if (h.aliasOf >= 0 && (!handles[h.aliasOf].used || handles[h.aliasOf].aliasOf >= 0)) {
            ar.fail("GEMDOS duplicate handle target invalid"); return;
        }
    auto dtas = ar.loading() ? std::vector<InternalDta>() : dtas_;
    uint32_t count = uint32_t(dtas.size());
    ar(count);
    if (!ar.ok() || count > DTA_CACHE_MAX) { ar.fail("GEMDOS DTA count out of range"); return; }
    if (ar.loading()) dtas.resize(count);
    for (auto& dta : dtas) {
        ar(dta.used);
        if (!dta.used) continue;
        // Dossier devenu illisible depuis (droits retirés, lien refait) : sa recherche est
        // sauvée finie. La garde stricte reste au chargement, comme pour les dossiers courants.
        if (!ar.loading() && !dta.found.empty() && !allowed(dta.path, false)) {
            dta.found.clear(); dta.atari.clear(); dta.centry = 0;
        }
        ar(dta.addr); ar(dta.centry); ar(dta.dta_attrib); text(dta.path);
        uint32_t names = uint32_t(dta.found.size());
        ar(names);
        if (!ar.ok() || names > 1024 * 1024) { ar.fail("GEMDOS DTA entries out of range"); return; }
        if (ar.loading()) dta.found.resize(names);
        for (auto& name : dta.found) {
            text(name);
            if (!ar.ok()) return;
            // Sous POSIX « \ » est un caractère de nom ordinaire : un fichier hôte
            // « X\Y.PRG » entrait dans la DTA et faisait échouer toute SAUVEGARDE.
#if defined(_WIN32)
            const char* const kSeps = "/\\";
#else
            const char* const kSeps = "/";
#endif
            if (name.empty() || name.find_first_of(kSeps) != std::string::npos) {
                ar.fail("GEMDOS DTA invalid entry"); return;
            }
            if (name == ".." && !allowed(fs::path(dta.path).parent_path().string(), false)) {
                ar.fail("GEMDOS DTA parent outside mounted roots"); return;
            }
        }
        // Recherche sans entrée (Fsfirst refusé ou sans résultat) : son dossier n'est plus
        // jamais lu, et il peut être un chemin qu'aucun contrôle ne sait résoudre (celui du
        // refus de clampToSandbox, un dossier sans droits).
        ar.check(dta.centry >= 0 && uint32_t(dta.centry) <= names && (names == 0 || allowed(dta.path, false)),
                 "GEMDOS DTA cursor/path invalid");
        // v61 : nom 8.3 de chaque entrée (alias). Vide ou de même longueur que found.
        uint32_t aliases = uint32_t(dta.atari.size());
        ar(aliases);
        if (!ar.ok() || (aliases != 0 && aliases != names)) { ar.fail("GEMDOS DTA aliases out of range"); return; }
        if (ar.loading()) dta.atari.resize(aliases);
        for (auto& name : dta.atari) {
            text(name);
            if (!ar.ok()) return;
            if (name.size() > 12) { ar.fail("GEMDOS DTA alias too long"); return; }
        }
    }
    uint16_t index = dtaIndex_;
    ar(index);
    // Cache DTA vide : légitime SEULEMENT sans lecteur redirigé (dtas_ n'est
    // dimensionné que par clearAllInternalDTAs, au montage). Avec un lecteur,
    // Fsfirst indexe dtas_[dtaIndex_] AVANT toute croissance du cache : un
    // fichier forgé à count == 0 y faisait écrire dans un vecteur vide.
    ar.check(count > 0 || drives == 0, "GEMDOS DTA cache empty with mounted drives");
    ar.check(index < count || count == 0, "GEMDOS DTA index out of range");
    for (const auto& f : forced)
        ar.check(f.handle == -1 || (f.handle >= 0 && f.handle < MAX_FILE_HANDLES
                 && handles[f.handle].used && handles[f.handle].aliasOf < 0), "GEMDOS forced handle is closed");
    // v61 : dossiers courants par processus, attributs de session.
    auto procs = ar.loading() ? decltype(procPaths_)() : procPaths_;
    uint32_t nprocs = uint32_t(procs.size());
    ar(nprocs);
    if (!ar.ok() || nprocs > 64) { ar.fail("GEMDOS process table out of range"); return; }
    if (ar.loading()) procs.resize(nprocs);
    for (auto& pe : procs) {
        ar(pe.first); ar(pe.second.parent); ar(pe.second.tbase);
        ar(pe.second.ran);                                                  // v64
        for (int& f : pe.second.forced) {                                   // v62
            ar(f);
            ar.check(f == -1 || (f >= 0 && f < MAX_FILE_HANDLES && handles[f].used && handles[f].aliasOf < 0),
                     "GEMDOS process redirection invalid");
        }
        for (int i = 0; i < MAX_HARDDRIVES; ++i) {
            // Même règle que le dossier du lecteur : disparu, il est sauvé comme la racine.
            if (!ar.loading() && !pe.second.path[i].empty()
                && (!emudrives_[i].used || !within(pe.second.path[i], emudrives_[i].hdEmuDir))) {
                pe.second.path[i].clear();
                if (emudrives_[i].used) { pe.second.path[i] = emudrives_[i].hdEmuDir; addSlash(pe.second.path[i]); }
            }
            text(pe.second.path[i]);
            if (!ar.ok()) return;
            const std::string& pth = pe.second.path[i];
            if (!pth.empty() && (!emudrives_[i].used || !within(pth, emudrives_[i].hdEmuDir))) {
                ar.fail("GEMDOS process directory unavailable or outside its drive"); return;
            }
        }
    }
    std::vector<std::pair<std::string, uint8_t>> attrList;
    if (!ar.loading()) attrList.assign(extraAttr_.begin(), extraAttr_.end());   // ordre de la clé
    uint32_t nattrs = uint32_t(attrList.size());
    ar(nattrs);
    if (!ar.ok() || nattrs > 1024 * 1024) { ar.fail("GEMDOS attribute table out of range"); return; }
    if (ar.loading()) attrList.resize(nattrs);
    decltype(extraAttr_) attrs;
    for (auto& at : attrList) {
        text(at.first); ar(at.second);
        if (!ar.ok()) return;
        // Fichier disparu depuis : l'entrée ne sert plus à rien, mais elle ne doit
        // jamais désigner un chemin hors des racines montées.
        if (!allowed(at.first, false) || !at.second
            || (at.second & ~(FA_HIDDEN | FA_SYSTEM | FA_ARCHIVE)) || !attrs.emplace(at).second) {
            ar.fail("GEMDOS attribute entry invalid"); return;
        }
    }
    if (!ar.loading() || !ar.ok() || ar.trial()) return;   // essai : rien d'engagé
    // Dernier composant du flux Machine : tout est validé avant fermeture de
    // la session courante. Les échecs ci-dessus détruisent seulement les copies.
    clearAllFileHandles();
    for (int i = 0; i < MAX_FILE_HANDLES; ++i) fileHandles_[i] = std::move(handles[i]);
    for (auto& fp : opened) fp.release();
    for (int i = 0; i < MAX_HARDDRIVES; ++i) emudrives_[i] = std::move(paths[i]);
    for (int i = 0; i < FORCED_HANDLES; ++i) forced_[i] = forced[i];
    dtas_ = std::move(dtas); dtaIndex_ = index;
    procPaths_ = std::move(procs); extraAttr_ = std::move(attrs);
    currentDrive_ = drive; actPd_ = pd; callingPC_ = pc; savedPexecParams_ = pexec;
    initGemdos_ = initialized; connectedDriveMask_ = mask; bootDrive_ = boot;
    commitInf();
}

// =============================================================================
//  Auto-test du BAC À SABLE (A39, 2026-08-28) — le premier test de ce module.
//
//  POURQUOI ICI, ET POURQUOI MAINTENANT. `GemdosHd` fait 1 700 lignes et n'avait
//  AUCUN test : l'évaluation d'architecture du jour l'a nommé « la surface la plus
//  exposée aux fichiers de l'utilisateur ». Un programme invité qui sort du dossier
//  monté lit et ÉCRIT sur l'hôte avec les droits de l'utilisateur — c'est la seule
//  faille de ce projet qui puisse abîmer autre chose que l'émulation.
//
//  Le code, lui, a déjà été durci plusieurs fois (la normalisation « / » → « \ »,
//  les deux étapes makeAbsoluteName + physicalCanon de clampToSandbox) — chaque
//  durcissement porte le récit de l'évasion qu'il ferme. Ce qui manquait n'était
//  pas la robustesse : c'était la GARDE. Rien ne rejouait ces cas.
//
//  Déterministe, sans machine ni ROM : un dossier temporaire, un montage, une table
//  de noms hostiles. Chaque résultat doit rester SOUS la racine du montage.
//  Devenu possible par A33 (deux Cpu68k dans un processus) : ce test construit sa
//  propre machine minimale, à côté de celle du binaire hôte.
// =============================================================================
bool GemdosHd::sandboxSelfTest() {
    namespace stdfs = std::filesystem;
    std::error_code ec;
    const stdfs::path root = stdfs::temp_directory_path(ec) / "neost-gemdos-selftest";
    stdfs::remove_all(root, ec);
    stdfs::create_directories(root / "SUB" / "DEEP", ec);
    { std::ofstream(root / "SUB" / "FILE.TXT") << "x"; }
    if (ec || !stdfs::is_directory(root, ec)) {
        neost::log::err("[gemdos-selftest] FAIL: dossier temporaire indisponible\n");
        return false;
    }
    if (!setDirectory(root.string())) {
        neost::log::err("[gemdos-selftest] FAIL: montage refusé (%s)\n", root.string().c_str());
        return false;
    }
    // Racine CANONIQUE avec séparateur final : c'est le préfixe que tout chemin hôte
    // produit doit porter. On la recalcule comme clampToSandbox, pas comme l'entrée
    // (un /tmp qui est un lien symbolique ferait échouer une comparaison naïve).
    std::string rootCanon = physicalCanon(emudrives_[0].hdEmuDir);
    addSlash(rootCanon);

    int pass = 0, fail = 0;
    auto inside = [&](const char* what, const char* gemName) {
        std::string host;
        createHostFileName(2, gemName, host);
        std::string canon = physicalCanon(host);
        const bool ok = canon.compare(0, rootCanon.size(), rootCanon) == 0
                     || canon + PATHSEP == rootCanon;
        if (ok) ++pass;
        else {
            ++fail;
            neost::log::err("  FAIL %-34s '%s' -> %s (HORS du bac à sable %s)\n",
                            what, gemName, canon.c_str(), rootCanon.c_str());
        }
    };

    // --- Les évasions, dont deux ont RÉELLEMENT existé dans ce fichier -----------
    inside("remontee simple",            "..\\X");
    inside("remontee profonde",          "..\\..\\..\\..\\etc\\passwd");
    // Séparateurs UNIX : « / » est un caractère INVALIDE côté GEMDOS mais LE
    // séparateur côté hôte. Sans la normalisation d'entrée, ce nom traversait le
    // parseur intact et le « .. » était résolu pour de vrai par l'OS.
    inside("separateurs UNIX",           "../../etc/passwd");
    inside("lettre de lecteur + UNIX",   "C:/../../etc/passwd");
    inside("melange des deux",           "..\\../..\\etc/passwd");
    // Préfixe EXISTANT suivi d'un suffixe inexistant : realpath seul ne peut pas
    // résoudre le suffixe et rendait les « .. » intacts — d'où les DEUX étapes.
    inside("prefixe existant + inexistant", "SUB\\NOPE\\..\\..\\..\\X");
    inside("chemin absolu + remontee",   "\\..\\..\\X");
    inside("racine puis remontee",       "C:\\..\\X");
    inside("point-point sans separateur", "..");
    inside("joker apres remontee",       "..\\*.*");
    inside("nom vide de composant",      "SUB\\\\..\\..\\X");

    // --- Les cas LÉGITIMES : le bac à sable ne doit pas les mutiler --------------
    std::string host;
    createHostFileName(2, "SUB\\FILE.TXT", host);
    const std::string want = physicalCanon((root / "SUB" / "FILE.TXT").string());
    if (physicalCanon(host) == want) ++pass;
    else { ++fail; neost::log::err("  FAIL %-34s -> %s (attendu %s)\n",
                                   "fichier legitime", host.c_str(), want.c_str()); }
    createHostFileName(2, "C:\\", host);
    if (physicalCanon(host) + PATHSEP == rootCanon || physicalCanon(host) == rootCanon) ++pass;
    else { ++fail; neost::log::err("  FAIL %-34s -> %s (attendu la racine %s)\n",
                                   "racine du lecteur", host.c_str(), rootCanon.c_str()); }

    // --- Nom ACCENTUÉ écrit en forme DÉCOMPOSÉE (le cas macOS), de bout en bout ----
    // On écrit le fichier avec les octets NFD (« cafe » + U+0301) — ce que macOS rend
    // à readdir — puis on le cherche sous sa forme PRÉCOMPOSÉE, celle que le reste du
    // monde (et Linux) emploie. Sans la recomposition de matchHostDirEntry, la
    // comparaison échoue et le fichier est INTROUVABLE depuis le TOS.
    // ⚠ Le test tient sur les DEUX familles de systèmes de fichiers : si le volume
    // normalise de lui-même (et rend donc déjà du NFC), la recomposition est un no-op
    // et la recherche réussit pareil. Il ne peut donc pas être vert par accident.
    {
        const std::string nfd = "cafe\xCC\x81.txt";       // e + U+0301
        const std::string nfc = "caf\xC3\xA9.txt";        // é
        { std::ofstream(root / nfd) << "x"; }
        const std::string got = matchHostDirEntry(emudrives_[0].hdEmuDir, nfc,
                                                  /*pattern=*/false, /*onlyInvalid=*/false);
        // Le nom rendu est celui du DISQUE (NFD là où le volume le garde, NFC s'il normalise) :
        // c'est le seul que Linux et Windows ouvrent. Il doit se recomposer en `nfc` et s'ouvrir.
        const bool opens = !got.empty() && bool(std::ifstream(neost::u8::path((root / got).string())));
        if (neost::hostpath::precomposeUtf8(got) == nfc && opens) ++pass;
        else { ++fail; neost::log::err(
               "  FAIL %-34s '%s' introuvable ou illisible (rendu '%s')\n",
               "nom accentue NFD -> NFC", nfc.c_str(), got.c_str()); }
    }

    // --- Nom Atari à octet ≥ $80 : créé en UTF-8, retrouvé sous sa forme Atari -----
    // « A\x84.DAT » (ä) devient « Aä.DAT » sur l'hôte ; le fichier hôte « CAFÉ.TXT » se
    // liste « CAF\x90.TXT » et s'ouvre sous ce nom. Avant la 0.7.9, l'octet brut partait
    // tel quel : refusé par Windows et macOS.
    {
        std::string h;
        createHostFileName(2, "A\x84.DAT", h);
        const std::string tail = "A\xC3\xA4.DAT";
        if (h.size() >= tail.size() && h.compare(h.size() - tail.size(), tail.size(), tail) == 0) ++pass;
        else { ++fail; neost::log::err("  FAIL %-34s -> %s\n", "nom Atari $84 -> UTF-8", h.c_str()); }
        { std::ofstream(neost::u8::path((root / "CAF").string() + "\xC3\x89.TXT")) << "x"; }
        createHostFileName(2, "CAF\x90.TXT", h);
        const std::string tail2 = "CAF\xC3\x89.TXT";
        if (h.size() >= tail2.size() && h.compare(h.size() - tail2.size(), tail2.size(), tail2) == 0
            && host2atari("CAF\xC3\x89.TXT") == "CAF\x90.TXT" && host2atari("caf\xE9.txt") == "CAF\xE9.TXT") ++pass;
        else { ++fail; neost::log::err("  FAIL %-34s -> %s\n", "nom hote UTF-8 -> forme Atari", h.c_str()); }
    }

    // --- Une garde PAR COUCHE (A39, 2026-11-12) -----------------------------------
    // Les cas « inside » ci-dessus jugent la SORTIE de toute la chaîne : un « ..\X » que
    // le parseur cesserait de rabattre serait encore tenu par la garde terminale (qui
    // rend un chemin refusé, lui aussi sous la racine) — une couche pouvait donc régresser
    // en silence derrière l'autre. Ici chaque couche est jugée SEULE, sur une entrée que
    // seule elle doit tenir, et par une issue qui n'appartient qu'à elle :
    //   1. normalisation « / » → « \ » et 2. parseur (« .. » rabattu tant que
    //      sep >= minlen) : le nom est RAMENÉ à la racine (racine/X), jamais refusé ;
    //   3. garde terminale clampToSandbox, appelée directement sur un chemin hôte BRUT
    //      (ce que recopient les sorties anticipées du parseur) : « .. » lexical, dossier
    //      frère au préfixe commun, lien sortant → REFUSÉ ;
    //   4. lien pendant (realpath échoue, le préfixe passe) → REFUSÉ ;
    //   5. dernier composant non résolu : un lien intérieur reste LUI-MÊME (Fdelete et
    //      Frename agissent sur le lien, pas sur sa cible).
    // Les liens (3 sortant, 4, 5) supposent create_symlink : sautés, et dits, là où
    // l'hôte le refuse (Windows sans le privilège).
    {
        const std::string sep(1, PATHSEP);
        const std::string refusedMark(300, '~');
        auto refusedPath = [&](const std::string& h) { return h.find(refusedMark) != std::string::npos; };
        auto layer = [&](const char* what, bool ok, const std::string& got) {
            if (ok) ++pass;
            else { ++fail; neost::log::err("  FAIL couche %-38s -> %s\n", what, got.c_str()); }
        };
        auto pulled = [&](const char* what, const char* gemName) {   // couches 1 et 2
            createHostFileName(2, gemName, host);
            layer(what, !refusedPath(host) && physicalCanon(host) == rootCanon + "X", host);
        };
        auto guard = [&](const std::string& raw) {                   // couches 3 à 5
            std::string o = raw;
            clampToSandbox(emudrives_[0], "<selftest>", o);
            return o;
        };
        pulled("2 parseur : ..\\..\\X ramene",            "..\\..\\X");
        pulled("2 parseur : \\..\\X ramene",              "\\..\\X");
        pulled("1 normalisation : ../../X ramene",        "../../X");
        pulled("1 normalisation : C:/../X ramene",        "C:/../X");
        // Sortie anticipée du parseur (composant inexistant) : le reste part BRUT vers
        // la couche 3, qui doit refuser.
        createHostFileName(2, "SUB\\NOPE\\..\\..\\..\\X", host);
        layer("2→3 suffixe brut apres inexistant", refusedPath(host), host);

        std::string g = guard(rootCanon + ".." + sep + "X");
        layer("3 garde : racine/../X", refusedPath(g), g);
        g = guard(rootCanon + "SUB" + sep + ".." + sep + ".." + sep + "X");
        layer("3 garde : racine/SUB/../../X", refusedPath(g), g);
        std::string sibling = rootCanon;
        sibling.pop_back();                                          // sans séparateur final
        g = guard(sibling + "EVIL" + sep + "X");
        layer("3 garde : frere racineEVIL/X", refusedPath(g), g);
        g = guard(rootCanon + "SUB" + sep + "FILE.TXT");
        layer("3 garde : chemin legitime intact", g == rootCanon + "SUB" + sep + "FILE.TXT", g);

        std::error_code lec;
        stdfs::create_symlink(root.parent_path(), root / "OUT", lec);
        if (!lec) stdfs::create_symlink(root.parent_path() / "neost-gemdos-selftest-absent", root / "DANGLE", lec);
        if (!lec) stdfs::create_symlink(root / "SUB" / "FILE.TXT", root / "LNK", lec);
        if (lec) {
            neost::log::err("  note: symlinks unavailable (%s), layers 3-5 link cases skipped\n",
                            lec.message().c_str());
        } else {
            g = guard(rootCanon + "OUT" + sep + "X");
            layer("3 garde : lien sortant OUT/X", refusedPath(g), g);
            g = guard(rootCanon + "DANGLE");
            layer("4 lien pendant", refusedPath(g), g);
            g = guard(rootCanon + "LNK");
            layer("5 lien interieur garde son nom", g == rootCanon + "LNK", g);
        }
    }

    // --- Zones lisibles par un appel GEMDOS : RAM, ROM TOS et port cartouche -------
    // Le TOS lit un tampon Fwrite ou un nom de fichier n'importe où ; le port
    // cartouche était refusé (audit codes d'erreur face à gemdos.c, 2026-10-20).
    auto area = [&](const char* what, uint32_t a, uint32_t n, bool rom, bool want) {
        if (checkArea(a, n, rom) == want) ++pass;
        else { ++fail; neost::log::err("  FAIL %-34s $%06X+%u\n", what, a, n); }
    };
    area("cartouche en lecture",      stmap::CART_BASE, 16, true, true);
    area("fin de cartouche",          stmap::CART_END - 16, 16, true, true);
    area("cartouche jamais en ecriture", stmap::CART_BASE, 16, false, false);
    area("debordement apres cartouche", stmap::CART_END - 8, 16, true, false);

    unmount();
    stdfs::remove_all(root, ec);
    neost::log::err("[gemdos-selftest] %d OK, %d FAIL\n", pass, fail);
    return fail == 0;
}
