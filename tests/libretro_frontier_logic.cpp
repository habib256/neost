// =============================================================================
//  libretro_frontier_logic.cpp — Ce qu'un frontend libretro exige du cœur, gardé
//  sans ROM ni frontend (docs/LIBRETRO.md, TODO § 7 « Cœur libretro ») :
//
//   · testMediaState         — états AUTONOMES (Machine::saveStateWithMedia) : le
//     blob porte la disquette, la reprise la rend en mémoire ET dans le fichier hôte.
//     Une trame jouée par anticipation qui écrit sur la disquette doit être défaite
//     par la reprise de l'état. Ici l'« écriture » est un échange de contenu par
//     remontage : même chemin de remontée (Fdc::restoreMedia) qu'une écriture
//     secteur, que Fdc::mediaSelfTest couvre déjà pour le retour arrière.
//   · testMachineReconstruct — retro_unload_game puis retro_load_game dans le même
//     processus : une Machine reconstruite repart du MÊME état qu'une première,
//     rien ne fuit d'une instance à l'autre par un état de processus.
//   · testAvTracker          — taille et cadence annoncées sur un changement STABLE
//     (SET_GEOMETRY, SET_SYSTEM_AV_INFO), pas sur une trame isolée.
//   · testLogSink            — les journaux du cœur se détournent (retro_log_printf)
//     et reviennent sur stderr quand le puits est retiré.
//
//  Sans ROM : la Machine tourne sur une ROM nulle (BRA sur place), comme
//  machine_fdc_media_vbl_logic.cpp.
// =============================================================================
#include "audio/DriveSoundMix.hpp"
#include "TestTemp.hpp"   // dossiers temporaires par processus
#include "core/Machine.hpp"
#include "core/Rewind.hpp"
#include "util/Log.hpp"
#include "core/Pacing.hpp"
#include "io/StJoyBits.hpp"
#include "libretro/InputMap.hpp"
#include "libretro/Cheats.hpp"
#include "libretro/Osk.hpp"
#include "libretro/LogLevel.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

namespace {
constexpr std::size_t kSize = 737280;   // 720 Ko : 80 pistes, 9 secteurs, 2 faces

std::vector<uint8_t> makeImage(uint8_t fill) {
    std::vector<uint8_t> v(kSize, fill);
    v[0x13] = 0xA0; v[0x14] = 0x05;      // BPB : 1440 secteurs
    v[0x18] = 9;    v[0x19] = 0;         // 9 secteurs par piste (mot LE)
    v[0x1A] = 2;    v[0x1B] = 0;         // 2 faces (mot LE)
    return v;
}
void writeFile(const std::string& path, const std::vector<uint8_t>& v) {
    std::ofstream o(path, std::ios::binary | std::ios::trunc);
    o.write(reinterpret_cast<const char*>(v.data()), std::streamsize(v.size()));
}
std::vector<uint8_t> readFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(f), {});
}
std::unique_ptr<Machine> makeMachine() {
    auto m = std::make_unique<Machine>(1024u * 1024u, CpuCore::Moira, MachineType::St);
    m->bus.rom.assign(0x30000, 0);
    m->bus.romBase = 0xE00000;
    const uint8_t rom[] = {0, 1, 0, 0, 0, 0xE0, 0, 8, 0x60, 0xFE};   // BRA sur place
    std::copy(std::begin(rom), std::end(rom), m->bus.rom.begin());
    m->reset();
    // Horloges RTC, IKBD et UltraSatan figées, comme l'adaptateur les fige : lues sur
    // l'heure de l'hôte, elles faisaient différer deux machines construites de part et
    // d'autre d'un changement de seconde (machine-reconstruct, rouge par intermittence
    // sous ASan, plus lent).
    m->freezeHostClocks();
    return m;
}
}  // namespace

int testMediaState() {
    namespace fs = std::filesystem;
    int failures = 0;
    auto check = [&](bool ok, const char* what) {
        if (ok) return;
        ++failures;
        std::fprintf(stderr, "[media-state] FAIL %s\n", what);
    };
    std::error_code ec;
    const fs::path dir = neost::testtmp::root()
        / ("neost_media_state_" + std::to_string(reinterpret_cast<std::uintptr_t>(&ec)));
    fs::create_directories(dir, ec);
    const std::string pathA = (dir / "a.st").string(), pathB = (dir / "b.st").string();
    const auto imageA = makeImage(0x11), imageB = makeImage(0x22), imageA2 = makeImage(0x33);
    writeFile(pathA, imageA);
    writeFile(pathB, imageB);

    auto m = makeMachine();
    check(m->loadDisk(pathA), "mount A");
    for (int i = 0; i < 3; ++i) m->runFrame();

    std::vector<uint8_t> blob, again;
    check(m->saveStateWithMedia(blob), "save with media");
    check(m->saveStateWithMedia(again) && again == blob, "two saves in a row are identical");

    // Le contenu de A change (le fichier hôte avec) : la reprise doit le défaire.
    writeFile(pathA, imageA2);
    m->fdc.eject(0);
    check(m->loadDisk(pathA), "remount A with new content");
    m->runFrame();
    check(m->loadStateWithMedia(blob.data(), blob.size()), "load with media");
    check(readFile(pathA) == imageA, "host file of A restored");
    check(m->saveStateWithMedia(again) && again == blob, "re-save after load matches the blob");

    // Disquette échangée (B en A) : la reprise remonte A. Même taille de média, même
    // taille d'état, trames jouées ou non — retro_serialize_size ne bouge pas.
    m->fdc.eject(0);
    check(m->loadDisk(pathB), "swap to B");
    for (int i = 0; i < 10; ++i) m->runFrame();
    std::vector<uint8_t> swapped;
    check(m->saveStateWithMedia(swapped) && swapped.size() == blob.size(),
          "same-size floppy and more frames: same state size");
    check(m->loadStateWithMedia(blob.data(), blob.size()), "load after a swap");
    check(m->fdc.mountedPath(0) == pathA, "drive A holds A again");

    // Lecteur vidé après la sauvegarde : la reprise remonte A ; et l'inverse, un état
    // pris lecteur vide éjecte la disquette montée depuis.
    m->fdc.eject(0);
    check(m->loadStateWithMedia(blob.data(), blob.size()), "load into an empty drive");
    check(m->fdc.inserted(0), "drive A filled again");
    m->fdc.eject(0);
    std::vector<uint8_t> empty;
    check(m->saveStateWithMedia(empty), "save with an empty drive");
    check(m->loadDisk(pathB), "mount B after the empty save");
    check(m->loadStateWithMedia(empty.data(), empty.size()), "load the empty-drive state");
    check(!m->fdc.inserted(0), "drive A empty again");

    // Fichier de A disparu (page web rechargée) : refusé par défaut ; recréé depuis le
    // blob sur demande, à l'identique, et jamais par-dessus un fichier présent.
    m->fdc.eject(0);
    fs::remove(pathA, ec);
    check(!m->loadStateWithMedia(blob.data(), blob.size()), "missing floppy file refused by default");
    check(!fs::exists(pathA), "nothing recreated by default");
    check(m->loadStateWithMedia(blob.data(), blob.size(), /*recreateMissing=*/true),
          "missing floppy file recreated on request");
    check(readFile(pathA) == imageA, "recreated file holds the saved image");
    check(Machine::isStateWithMedia(blob.data(), blob.size()) && m->stateWithMediaHeaderOk(blob.data(), blob.size()),
          "media state recognised, header accepted");

    // A a reçu de nouvelles écritures et B a été déplacée. Un refus doit laisser
    // la RAM, les deux lecteurs, le fichier A et les deux instantanés au présent.
    {
        Rewind rewind;
        rewind.setEnabled(true);
        rewind.setInterval(2);
        auto capture = [&] {
            for (int i = 0; i < 2; ++i) { m->runFrame(); rewind.onFrame(*m); }
        };
        check(m->enableNetUsbee() && m->isp1160.attach(0, UsbDevice::Kind::Keyboard),
              "attach USB keyboard");
        check(m->loadDiskB(pathB), "mount second floppy");
        capture();
        std::vector<uint8_t> twoDrives, present;
        check(m->saveStateWithMedia(twoDrives), "save two drives");
        m->fdc.eject(1);
        fs::rename(pathB, pathB + ".moved", ec);
        check(!ec, "move B away");
        writeFile(pathA, imageA2);
        check(m->loadDisk(pathA), "remount updated A");
        capture();
        check(m->saveStateWithMedia(present), "save present before refusal");
        std::string why;
        check(!rewind.stepBack(*m, &why) && rewind.count() == 2, "refused rewind keeps history");
        check(m->saveStateWithMedia(again) && again == present && readFile(pathA) == imageA2,
              "refused rewind preserves machine, drives and host file");
        check(!m->loadStateWithMedia(twoDrives.data(), twoDrives.size()), "missing B refuses state");
        check(m->saveStateWithMedia(again) && again == present && readFile(pathA) == imageA2,
              "refused load preserves machine, drives and host file");
        fs::rename(pathB + ".moved", pathB, ec);
        check(!ec, "bring B back");
        // La souris à la place du clavier est refusée dans le corps de l'état,
        // après validation des deux fichiers disquette et de l'en-tête machine.
        check(m->isp1160.attach(0, UsbDevice::Kind::Mouse), "replace USB keyboard with mouse");
        check(m->saveStateWithMedia(present), "save present USB configuration");
        check(!m->loadStateWithMedia(twoDrives.data(), twoDrives.size()), "USB mismatch refuses state");
        check(m->saveStateWithMedia(again) && again == present && readFile(pathA) == imageA2,
              "refused body preserves both drives and host file");
        fs::remove(pathA, ec);
        check(!m->loadStateWithMedia(twoDrives.data(), twoDrives.size(), true)
                  && !fs::exists(pathA) && m->saveStateWithMedia(again) && again == present,
              "refused body undoes optional recreation of a missing file");
        writeFile(pathA, imageA2);
        check(m->isp1160.attach(0, UsbDevice::Kind::Keyboard), "restore USB keyboard");
        check(rewind.stepBack(*m, &why) && rewind.count() == 1, "retry rewind after B returns");
        check(m->saveStateWithMedia(again) && again == twoDrives && readFile(pathA) == imageA,
              "retry restores both drives and the host file");
        m->isp1160.attach(0, UsbDevice::Kind::None);
        m->disableNetUsbee();
    }

    // Même chose pour une .msa et une .dim : recréées DANS LEUR CONTENEUR (export honnête),
    // puis remontées avec le même contenu.
    for (const char* ext : {".msa", ".dim"}) {
        const std::string other = (dir / (std::string("c") + ext)).string();
        auto c = makeMachine();
        writeFile(other, imageA);                       // contenu brut, reconnu au montage …
        check(c->loadDisk(other), "mount the container path");
        std::vector<uint8_t> st1;
        check(c->saveStateWithMedia(st1), "save on the container path");
        c->fdc.eject(0);
        fs::remove(other, ec);                          // … puis disparu
        check(c->loadStateWithMedia(st1.data(), st1.size(), true), "container recreated");
        const auto bytes = readFile(other);
        const bool tagged = std::string(ext) == ".msa" ? (bytes.size() > 2 && bytes[0] == 0x0E && bytes[1] == 0x0F)
                                                       : (bytes.size() == imageA.size() + 32 && bytes[0] == 'B' && bytes[1] == 'B');
        check(tagged, "recreated file carries its container header");
        std::vector<uint8_t> st2;
        check(c->saveStateWithMedia(st2) && st2 == st1, "recreated container mounts the same image");
    }

    // Une autre Machine (même configuration) reprend le blob : rien ne dépend des
    // générations de la session qui l'a écrit.
    auto other = makeMachine();
    check(other->loadStateWithMedia(blob.data(), blob.size()), "load into a fresh machine");
    std::vector<uint8_t> fromOther;
    check(other->saveStateWithMedia(fromOther) && fromOther == blob, "fresh machine re-saves the same blob");

    // Taille fixe (libretro) : le blob complété par des zéros se reprend tel quel.
    std::vector<uint8_t> padded = blob;
    padded.resize(blob.size() + 4096, 0);
    check(m->loadStateWithMedia(padded.data(), padded.size()), "zero-padded blob accepted");

    // Refus : un blob tronqué, un octet de disquette corrompu, un .state nu.
    check(!m->loadStateWithMedia(blob.data(), blob.size() - 1), "truncated blob refused");
    std::vector<uint8_t> bad = blob;
    bad[bad.size() - 100] ^= 0xFF;
    check(!m->loadStateWithMedia(bad.data(), bad.size()), "corrupt media refused");
    std::vector<uint8_t> plain;
    check(m->saveState(plain) && !m->loadStateWithMedia(plain.data(), plain.size()), "plain .state refused");

    other.reset();
    m.reset();

    {
        auto machine = makeMachine();
        Rewind rewind;
        rewind.setEnabled(true);
        rewind.setInterval(1);
        for (int i = 0; i < 2; ++i) {
            machine->bus.ram[0x1000] = uint8_t(i);
            rewind.onFrame(*machine);
        }
        check(rewind.stepBack(*machine) && machine->bus.ram[0x1000] == 0,
              "rewind with interval one goes to the previous snapshot");
        check(!rewind.stepBack(*machine), "rewind at the oldest snapshot reports no progress");
        // Frise : saut direct à un instantané, âge et image de chacun.
        rewind.clear();
        rewind.setPictures(true);
        for (int i = 0; i < 5; ++i) {
            machine->bus.ram[0x1000] = uint8_t(10 + i);
            rewind.onFrame(*machine);
        }
        const double second = rewind.secondsAgo(1);
        check(rewind.count() == 5 && rewind.secondsAgo(4) == 0.0 && second > 0.03 && rewind.secondsAgo(0) > second
                  && rewind.picture(1).size() == std::size_t(Rewind::kPictureW) * Rewind::kPictureH,
              "each snapshot knows its age and its picture");
        check(!rewind.stepTo(*machine, 5) && rewind.count() == 5, "a snapshot that does not exist changes nothing");
        check(rewind.stepTo(*machine, 1) && machine->bus.ram[0x1000] == 11 && rewind.count() == 2 && rewind.secondsAgo(1) == 0.0,
              "stepTo restores the snapshot asked for and forgets the later ones");
        rewind.setPictures(false);

        rewind.clear();
        rewind.setInterval(2);
        rewind.onFrame(*machine);
        rewind.onFrame(*machine);
        machine->enableUltraSatan();
        rewind.onFrame(*machine);
        machine->disableUltraSatan();
        check(rewind.count() == 0, "a blocker present for one frame clears rewind history");
    }

    {
        // WAV PCM mono 8 bits, 48 kHz, deux échantillons constants à 0,5.
        const std::vector<uint8_t> wav = {
            'R','I','F','F', 38,0,0,0, 'W','A','V','E', 'f','m','t',' ', 16,0,0,0,
            1,0, 1,0, 0x80,0xBB,0,0, 0x80,0xBB,0,0, 1,0, 8,0,
            'd','a','t','a', 2,0,0,0, 192,192
        };
        const auto probe = (dir / "probe.wav").string();
        std::vector<float> pcm;
        auto sample = wav;
        sample[4] = 28;
        writeFile(probe, sample);
        check(!neost::DriveSoundMix::readWav(probe, 48000, pcm),
              "WAV: data beyond the declared RIFF boundary is ignored");
        sample = wav;
        sample.insert(sample.end(), {'J','U','N','K', 4,0,0,0, 0});
        sample[4] = uint8_t(sample.size() - 8);
        writeFile(probe, sample);
        check(!neost::DriveSoundMix::readWav(probe, 48000, pcm),
              "WAV: truncated chunk after valid PCM is refused");
        sample = wav;
        sample[4] = 40;
        sample[22] = 2;  // stéréo 8 bits, une trame et un canal seul
        sample[28] = 0x00; sample[29] = 0x77; sample[30] = 0x01;  // 96 000 octets/s
        sample[32] = 2;
        sample[40] = 3;
        sample.insert(sample.end(), {192, 0});
        writeFile(probe, sample);
        check(!neost::DriveSoundMix::readWav(probe, 48000, pcm),
              "WAV: a partial stereo frame is refused");
        sample = wav;
        sample[40] = 1;
        sample[45] = 0;  // bourrage du bloc de longueur impaire
        writeFile(probe, sample);
        check(neost::DriveSoundMix::readWav(probe, 11025, pcm) && pcm == std::vector<float>{0.5f},
              "WAV: a one-sample clip survives downsampling");

        neost::DriveSoundMix drive;
        auto longWav = wav;
        longWav.resize(44 + 960, 192);
        longWav[4] = 0xe4; longWav[5] = 3;   // 36 + 960 octets
        longWav[40] = 0xc0; longWav[41] = 3; // 960 octets de données
        writeFile((dir / "drive_seek.wav").string(), longWav);
        check(drive.load(dir.string(), 48000), "a standalone seek sound is recognised");
        drive.onEvent(FdcSound::Seek);
        std::vector<float> seek(2 * 961, 0.0f);
        drive.mix(seek.data(), 961, 1.0f);
        check(seek[0] == 0.0f && seek[960] == 0.5f && seek[961] == 0.5f
           && seek[1918] == 0.0f && seek[1920] == 0.0f,
              "a standalone seek is played with silent endpoints");

        for (int i = 0; i < 16; ++i) drive.onEvent(FdcSound::Seek);
        std::fill(seek.begin(), seek.end(), 0.0f);
        drive.mix(seek.data(), 961, 2.0f);
        const float peak = *std::max_element(seek.begin(), seek.end());
        check(peak > 0.9f && peak < 1.0f && seek[0] == 0.0f && seek[1918] == 0.0f,
              "overlapping seek effects pass through a smooth limiter");

        // Chargement accéléré : un bruit de tête par tour entendu ; à vitesse exacte, tous.
        auto heardSeeks = [&](bool hurried) {
            drive.reset();
            int count = 0;
            for (int frame = 0; frame < 50; ++frame) {          // une seconde
                if (hurried) drive.hurry();
                drive.onEvent(FdcSound::Seek);
                std::fill(seek.begin(), seek.end(), 0.0f);
                drive.mix(seek.data(), 960, 1.0f);
                count += *std::max_element(seek.begin(), seek.end()) > 0.1f;
            }
            return count;
        };
        check(heardSeeks(true) == 5 && heardSeeks(false) == 50,
              "a hurried load keeps the rhythm of a real drive, exact speed plays every move");

        fs::remove(dir / "drive_seek.wav", ec);
        writeFile((dir / "drive_spin.wav").string(), wav);
        check(drive.load(dir.string(), 96000), "load spin sound at 96 kHz");
        drive.setMotor(true);
        std::vector<float> spin(2 * 960);
        drive.mix(spin.data(), 960, 1.0f);
        check(std::abs(spin[2 * 479] - 0.25f) < 0.001f
           && std::abs(spin[2 * 959] - 0.5f) < 0.001f,
              "spin gain reaches half at 5 ms and full at 10 ms");

        // Deux jeux d'échantillons : Steem SSE (drive_*.wav) et MAME 3"½ (35_*.wav), reconnus aux
        // noms des fichiers. Longueurs distinctes pour savoir lequel joue.
        auto clip = [&](const fs::path& p, int frames) {
            auto w = wav;
            w.resize(44 + std::size_t(frames), 192);
            const uint32_t riff = 36 + uint32_t(frames), data = uint32_t(frames);
            for (int b = 0; b < 4; ++b) { w[4 + b] = uint8_t(riff >> (8 * b)); w[40 + b] = uint8_t(data >> (8 * b)); }
            writeFile(p.string(), w);
        };
        const fs::path steem = dir / "steem", mame = dir / "mame";
        fs::create_directories(steem, ec);
        fs::create_directories(mame, ec);
        clip(steem / "drive_spin.wav", 100); clip(steem / "drive_startup.wav", 110);
        clip(steem / "drive_seek.wav", 120); clip(steem / "drive_click.wav", 130);
        clip(mame / "35_spin_loaded.wav", 200); clip(mame / "35_spin_start_loaded.wav", 210);
        clip(mame / "35_spin_end.wav", 2000); clip(mame / "35_step_1_1.wav", 230);
        clip(mame / "35_seek_2ms.wav", 302); clip(mame / "35_seek_6ms.wav", 306);
        clip(mame / "35_seek_12ms.wav", 312); clip(mame / "35_seek_20ms.wav", 320);
        using Set = neost::DriveSoundMix::Set;
        check(neost::DriveSoundMix::detect(steem.string()) == Set::Steem
           && neost::DriveSoundMix::detect(mame.string()) == Set::Mame
           && neost::DriveSoundMix::detect((dir / "none").string()) == Set::None, "drive sound sets are told apart");
        check(neost::DriveSoundMix::fromName("mame") == Set::Mame && neost::DriveSoundMix::fromName("x") == Set::Steem
           && std::string(neost::DriveSoundMix::folder(Set::Mame)) == "mame_35"
           && std::string(neost::DriveSoundMix::folder(Set::Steem)) == "epson_smd480l", "set names and folders");
        neost::DriveSoundMix two;
        check(two.load(steem.string(), 48000) && two.set() == Set::Steem && two.seekFrames() == 120
           && two.clickFrames() == 130 && two.stopFrames() == 0, "Steem SSE set: four sounds, no motor stop");
        check(two.load(mame.string(), 48000) && two.set() == Set::Mame && two.clickFrames() == 230
           && two.startupFrames() == 210 && two.stopFrames() == 2000 && two.seekFrames() == 306,
              "MAME set: motor stop, and the 6 ms seek by default");
        two.setSeekStepMs(3);
        const bool fast = two.seekFrames() == 302;
        two.setSeekStepMs(30);
        check(fast && two.seekFrames() == 320, "MAME set: the seek closest to the step period");
        // Moteur coupé : le ronron s'éteint en 10 ms, l'arrêt du moteur sonne au-delà.
        two.setMotor(true);
        std::vector<float> run(2 * 400, 0.0f);
        two.mix(run.data(), 400, 1.0f);
        two.setMotor(false);
        std::vector<float> stop(2 * 1200, 0.0f);
        two.mix(stop.data(), 1200, 1.0f);
        check(stop[2 * 1000] > 0.4f, "MAME set: the motor stop plays after the spin has faded");
        check(two.load(steem.string(), 48000) && two.set() == Set::Steem && two.stopFrames() == 0,
              "back to Steem SSE: the MAME stop sound is gone");
    }

    fs::remove_all(dir, ec);
    std::printf("[media-state] %s\n", failures ? "FAIL" : "ok");
    return failures;
}

int testMachineReconstruct() {
    int failures = 0;
    auto check = [&](bool ok, const char* what) {
        if (ok) return;
        ++failures;
        std::fprintf(stderr, "[machine-reconstruct] FAIL %s\n", what);
    };
    std::vector<uint8_t> first, second;
    {
        auto m = makeMachine();
        for (int i = 0; i < 20; ++i) m->runFrame();
        check(m->saveState(first), "first machine saves");
    }
    {
        auto m = makeMachine();
        for (int i = 0; i < 20; ++i) m->runFrame();
        check(m->saveState(second), "second machine saves");
    }
    check(!first.empty() && first == second, "a rebuilt machine runs to the same state");
    std::printf("[machine-reconstruct] %s\n", failures ? "FAIL" : "ok");
    return failures;
}

int testLogSink() {
    int failures = 0;
    auto check = [&](bool ok, const char* what) {
        if (ok) return;
        ++failures;
        std::fprintf(stderr, "[log-sink] FAIL %s\n", what);
    };
    std::string got;
    neost::log::setSink([](const char* text, void* user) {
        *static_cast<std::string*>(user) += text;
    }, &got);
    neost::log::err("[test] %s %d\n", "value", 42);
    const std::string longText(3000, 'x');                 // au-delà du tampon de pile
    neost::log::err("%s|\n", longText.c_str());
    neost::log::setSink(nullptr);
    check(got == "[test] value 42\n" + longText + "|\n", "sink receives formatted text");
    // Niveaux libretro des lignes du cœur : diagnostics en DEBUG, échecs en WARN, suite
    // d'un message au niveau de sa tête.
    using neost::lr::CoreLogLevel;
    using neost::lr::coreLogLevel;
    check(coreLogLevel("[mfp] USART: 9600 baud, 8N1\n", CoreLogLevel::Warn) == CoreLogLevel::Debug,
          "a routine core line is DEBUG");
    check(coreLogLevel("[Bus] TOS loaded: etos192us.img\n", CoreLogLevel::Debug) == CoreLogLevel::Debug,
          "TOS loaded is DEBUG");
    check(coreLogLevel("[cpu] 68000 halted: double bus/address error\n", CoreLogLevel::Debug) == CoreLogLevel::Warn,
          "a halted CPU is WARN");
    check(coreLogLevel("[state] Rejected: other machine\n", CoreLogLevel::Debug) == CoreLogLevel::Warn,
          "a rejected state is WARN, whatever the case");
    check(coreLogLevel("[state] GEMDOS file restore refused; current session preserved\n", CoreLogLevel::Debug)
              == CoreLogLevel::Warn, "a refused restore is WARN");
    // Écritures perdues et fichiers de C: non rendus : « could not », sans autre mot d'échec.
    check(coreLogLevel("[acsi] could not save changed sectors to x.hd\n", CoreLogLevel::Debug) == CoreLogLevel::Warn,
          "lost hard disk writes are WARN");
    check(coreLogLevel("[gemdos] host files could not be taken back to the state: kept as they were\n", CoreLogLevel::Debug)
              == CoreLogLevel::Warn, "C: files not taken back is WARN");
    check(coreLogLevel("      The emulated machine is frozen until reset.\n", CoreLogLevel::Warn) == CoreLogLevel::Warn,
          "an indented line keeps the level of its head");
    check(static_cast<int>(CoreLogLevel::Warn) == RETRO_LOG_WARN && static_cast<int>(CoreLogLevel::Debug) == RETRO_LOG_DEBUG,
          "levels match retro_log_level");
    std::printf("[log-sink] %s\n", failures ? "FAIL" : "ok");
    return failures;
}

int testAvTracker() {
    using neost::pacing::AvTracker;
    int failures = 0;
    auto check = [&](bool ok, const char* what) {
        if (ok) return;
        ++failures;
        std::fprintf(stderr, "[av-tracker] FAIL %s\n", what);
    };
    constexpr int64_t kPal = 313 * 512, kNtsc = 263 * 508, kMono = 501 * 224;
    AvTracker t;
    check(t.onFrame(320, 200, kPal) == (AvTracker::Geometry | AvTracker::Timing), "first frame announces all");
    check(t.onFrame(320, 200, kPal) == AvTracker::None, "steady frame announces nothing");
    // Une trame isolée en 60 Hz : rien.
    check(t.onFrame(320, 200, kNtsc) == AvTracker::None, "isolated 60 Hz frame ignored");
    check(t.onFrame(320, 200, kPal) == AvTracker::None, "back to 50 Hz");
    // Passage durable en 60 Hz : annoncé à la 3e trame, cadence seule.
    check(t.onFrame(320, 200, kNtsc) == AvTracker::None, "60 Hz #1");
    check(t.onFrame(320, 200, kNtsc) == AvTracker::None, "60 Hz #2");
    check(t.onFrame(320, 200, kNtsc) == AvTracker::Timing, "60 Hz #3 announced");
    check(t.announced().frameCycles == kNtsc, "60 Hz retained");
    // Moniteur monochrome : taille ET cadence.
    t.onFrame(640, 400, kMono); t.onFrame(640, 400, kMono);
    check(t.onFrame(640, 400, kMono) == (AvTracker::Geometry | AvTracker::Timing), "mono announced");
    check(t.fps() > 71.0 && t.fps() < 71.5, "mono cadence about 71.2 Hz");
    std::printf("[av-tracker] %s\n", failures ? "FAIL" : "ok");
    return failures;
}

int testLibretroInputEdgeCases() {
    namespace fs = std::filesystem;
    using namespace lrinput;
    int failures = 0;
    auto check = [&](bool ok, const char* label) {
        if (!ok) {
            ++failures;
            std::fprintf(stderr, "[libretro-input] FAIL %s\n", label);
        }
    };
    const auto defaults = [](const char*, const char* fallback) { return std::string(fallback); };
    readOptions(defaults, true);
    setPortDevice(0, RETRO_DEVICE_JOYPAD);

    std::error_code ec;
    const fs::path dir = neost::testtmp::root()
        / ("neost_input_profiles_" + std::to_string(reinterpret_cast<std::uintptr_t>(&ec)));
    fs::create_directories(dir, ec);
    if (ec) {
        check(false, "create profile fixture directory");
        return failures;
    }
    const std::string disk = (dir / "Synthetic Witness.st").string();
    auto profile = [&](const char* text) {
        {
            std::ofstream out(dir / "input_profiles.txt", std::ios::binary);
            out << text;
        }
        loadProfiles(dir.string());
        const std::string title = selectProfile({disk});
        resetRuntime();
        return title;
    };
    writeFile(disk, {'1', '2', '3', '4', '5', '6', '7', '8', '9'});
    check(profile("\xEF\xBB\xBF[With BOM]\r\nmatch=synthetic witness\r\n") == "With BOM",
          "1: a UTF-8 BOM leaves the first profile readable");
    check(profile("[Bad checksum]\ncrc32=cbf43926junk\n[By name]\nmatch=synthetic witness\n") == "By name",
          "2: a malformed checksum cannot override a name match");
    // Ce fichier non vide a un CRC-32 IEEE égal à zéro.
    writeFile(disk, {0x9D, 0x0A, 0xD9, 0x6D});
    check(profile("[Exact zero]\ncrc32=00000000\n[By name]\nmatch=synthetic witness\n") == "Exact zero",
          "3: a zero checksum is distinct from a missing file");
    profile("[Swapped]\nmatch=synthetic witness\nports=swapped\nports=typo\n");
    check(portsSwapped(), "4: a malformed ports line leaves the previous setting intact");
    profile("[ ]\nmatch=synthetic witness\np1.b=key_space\n");
    PadState pads[kPorts]{};
    pads[0].buttons = 1u << RETRO_DEVICE_ID_JOYPAD_B;
    const Frame unnamed = step(pads);
    check((unnamed.ikbd[1] & stjoy::FIRE) && !unnamed.keys[0x39],
          "5: an unnamed section does not silently remap the controller");
    fs::remove_all(dir, ec);
    loadProfiles({});

    readOptions([](const char* key, const char* fallback) {
        return std::string(std::strcmp(key, "neost_deadzone") == 0 ? "30junk" : fallback);
    }, true);
    resetRuntime();
    pads[0] = {};
    pads[0].lx = 6500;
    check((step(pads).ikbd[1] & stjoy::RIGHT) != 0,
          "6: malformed joystick dead zone uses the normal threshold");

    readOptions([](const char* key, const char* fallback) {
        return std::string(std::strcmp(key, "neost_mouse_deadzone") == 0 ? "junk" : fallback);
    }, true);
    pads[0] = {};
    pads[0].rx = 2000;
    check(step(pads).mouseDx == 0.0, "7: malformed mouse dead zone follows the joystick setting");

    readOptions([](const char* key, const char* fallback) {
        if (std::strcmp(key, "neost_mouse_deadzone") == 0) return std::string("0");
        return std::string(std::strcmp(key, "neost_mouse_accel") == 0 ? "junk" : fallback);
    }, true);
    pads[0].rx = 16384;
    check(step(pads).mouseDx == 2.0, "8: malformed mouse acceleration keeps the quadratic default");

    readOptions([](const char* key, const char* fallback) {
        if (std::strcmp(key, "neost_p1_b") == 0) return std::string("autofire");
        return std::string(std::strcmp(key, "neost_autofire_rate") == 0 ? "junk" : fallback);
    }, true);
    resetRuntime();
    pads[0] = {};
    pads[0].buttons = 1u << RETRO_DEVICE_ID_JOYPAD_B;
    const Frame first = step(pads);
    const Frame second = step(pads);
    check(first.ikbd[1] == stjoy::FIRE && second.ikbd[1] == stjoy::FIRE && !step(pads).ikbd[1],
          "9: malformed autofire period uses the four-frame cycle");

    readOptions([](const char* key, const char* fallback) {
        return std::string(std::strcmp(key, "neost_p1_select") == 0 ? "swap_ports" : fallback);
    }, true);
    resetRuntime();
    pads[0].buttons = 1u << RETRO_DEVICE_ID_JOYPAD_SELECT;
    const bool swapped = (step(pads).actions & kActSwapPorts) && portsSwapped();
    readOptions([](const char* key, const char* fallback) {
        return std::string(std::strcmp(key, "neost_ports") == 0 ? "normal" : fallback);
    }, true);
    check(swapped && !portsSwapped(), "10: selecting Normal overrides an earlier in-game swap");
    readOptions(defaults, true);
    resetRuntime();

    std::printf("[libretro-input] 10 cases, %d FAIL\n", failures);
    return failures;
}

namespace {
// Q dans le clavier virtuel américain à 320 × 200 (X=28, Y=164).
bool pointerDown = false;
int16_t oskPointer(unsigned, unsigned device, unsigned index, unsigned id) {
    if (device != RETRO_DEVICE_POINTER || index != 0) return 0;
    if (id == RETRO_DEVICE_ID_POINTER_PRESSED) return pointerDown;
    if (id == RETRO_DEVICE_ID_POINTER_X) return -27000;
    if (id == RETRO_DEVICE_ID_POINTER_Y) return 21000;
    return 0;
}
}  // namespace

int testLibretroCheatsAndKeyboard() {
    using namespace neost::lr;
    int failures = 0;
    auto check = [&](bool ok, const char* label) {
        if (!ok) {
            ++failures;
            std::fprintf(stderr, "[libretro-cheats-osk] FAIL %s\n", label);
        }
    };
    std::vector<CheatWrite> writes;
    std::string err;
    check(parseCheat("\xEF\xBB\xBF" "$600:5A", writes, err) && writes.size() == 1 &&
          writes[0].addr == 0x600 && writes[0].value == 0x5A,
          "1: a UTF-8 BOM leaves the first cheat readable");
    check(parseCheat("600 5A 601 A5", writes, err) && writes.size() == 2 &&
          writes[0].value == 0x5A && writes[1].addr == 0x601 && writes[1].value == 0xA5,
          "2: multiple space-delimited writes on one line");
    check(parseCheat("600 5A 601=A5 602 FF", writes, err) && writes.size() == 3 &&
          writes[1].value == 0xA5 && writes[2].addr == 0x602,
          "3: both assignment styles can be pasted together");
    check(parseCheat("600 ? FF 5A", writes, err) && writes.size() == 1 &&
          writes[0].conditional && writes[0].compare == 0xFF && writes[0].value == 0x5A,
          "4: conditional space-delimited write with spaces around the question mark");
    const bool refused = !parseCheat("600:5A + broken", writes, err) && writes.empty() && !err.empty();
    check(refused && parseCheat("600:5A", writes, err) && err.empty(),
          "5: successful retry clears the previous error");

    const std::vector<uint32_t> frame(320 * 200);
    auto compose = [&] { composeOverlay(frame.data(), 320, 320, 200, {}, {}); };
    auto open = [&] {
        pointerDown = false;
        oskReset({});
        oskToggle();
        compose();
    };
    oskReset({});
    compose();
    helpToggle();
    pointerDown = true;
    const auto dismiss = oskInput(0, oskPointer);
    oskToggle();
    const auto stillDown = oskInput(0, oskPointer);
    check(dismiss.pointerOwned && stillDown.pointerOwned && !oskKeyHeld(0x10),
          "6: a contact that dismissed help cannot type after opening the keyboard");

    open();
    pointerDown = true;
    oskInput(0, oskPointer);
    const bool touching = oskKeyHeld(0x10);
    const auto disconnected = oskInput(0, nullptr);
    check(touching && !oskKeyHeld(0x10) && !disconnected.busy,
          "7: disconnecting pointer input releases the virtual key");

    oskReset({});
    oskUseDefaultBinding(true);
    constexpr uint32_t l3 = 1u << RETRO_DEVICE_ID_JOYPAD_L3;
    oskInput(l3, nullptr);
    oskUseDefaultBinding(false);
    oskInput(l3, nullptr);
    oskUseDefaultBinding(true);
    oskInput(0, nullptr);
    check(!oskOpen() && !helpOpen(), "8: an interrupted L3 gesture cannot toggle the overlay");

    open();
    oskReset({});
    oskToggle();
    pointerDown = true;
    const auto beforeVideo = oskInput(0, oskPointer);
    check(!beforeVideo.pointerOwned && !oskKeyHeld(0x10),
          "9: a new session cannot hit-test an old framebuffer");

    open();
    constexpr uint32_t right = 1u << RETRO_DEVICE_ID_JOYPAD_RIGHT;
    constexpr uint32_t down = 1u << RETRO_DEVICE_ID_JOYPAD_DOWN;
    auto cursor = [] {
        std::array<uint8_t, kOskStateBytes> state{};
        oskSave(state.data());
        return state[11];
    };
    oskInput(right, nullptr);
    oskInput(right | down, nullptr);
    const uint8_t before = cursor();
    oskInput(right, nullptr);
    check(cursor() != before, "10: releasing the newer direction resumes the one still held");
    oskReset({});
    pointerDown = false;
    std::printf("[libretro-cheats-osk] 10 cases, %d FAIL\n", failures);
    return failures;
}
