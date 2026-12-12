// =============================================================================
//  MidiOutHost.cpp — cf. MidiOutHost.hpp. API C d'AudioToolbox/CoreMIDI (pas
//  d'Objective-C) ; AUGraph est déprécié mais reste fonctionnel et suffit ici.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "audio/MidiOutHost.hpp"

#include <algorithm>

#include <chrono>
#include <cstdio>
#include <cstdlib>

#if defined(NEOST_MIDI_ALSA)
#include <alsa/asoundlib.h>
#include "audio/MidiAlsa.hpp"
#endif

#ifdef __APPLE__
#include <AudioToolbox/AudioToolbox.h>
#include <CoreMIDI/CoreMIDI.h>
#endif

#if defined(NEOST_MIDI_WINMM)
#include "audio/MidiWinmm.hpp"      // tire windows.h + mmsystem.h
#include <memory>

namespace {
// Un SysEx confié au pilote : le tampon ET l'en-tête doivent survivre jusqu'à
// MHDR_DONE (cf. sysex_ dans le .hpp). Alloués un par un et jamais déplacés — le
// pilote garde l'adresse de l'en-tête, qu'un vector qui réalloue rendrait pendante.
struct SysExJob {
    HMIDIOUT h = nullptr;
    MIDIHDR  hdr{};
    std::vector<uint8_t> buf;
};
using SysExJobs = std::vector<std::unique_ptr<SysExJob>>;
} // namespace
#endif

namespace { constexpr uint8_t kPanicCc[] = {120, 121, 123}; }   // cf. panic()

MidiOutHost::MidiOutHost() {
    worker_ = std::thread([this] { workerLoop(); });
}
MidiOutHost::~MidiOutHost() {
    { std::lock_guard<std::mutex> lk(mtx_); stop_ = true; }
    cv_.notify_all();
    if (worker_.joinable()) worker_.join();
    closeSynth(); closeDestinations(); closeVirtualPort();
}

// -----------------------------------------------------------------------------
//  Livraison horodatée
// -----------------------------------------------------------------------------
void MidiOutHost::anchor(int64_t cycle, std::chrono::steady_clock::time_point hostTime, int speed) {
    {
        std::lock_guard<std::mutex> lk(mtx_);
        anchorCycle_ = cycle; anchorHost_ = hostTime; anchored_ = true;
        anchorSpeed_ = speed;
        // Une trame sans octet du ST (entre deux horloges lentes) doit tout de même
        // faire partir les Quarter Frames dus : l'ancre de trame les rattrape.
        mtc_.setCpuHz(neost::pacing::cpuHz());
        mtc_.advance(cycle, [this](const uint8_t* m, int l, int64_t c) { injectAt_(m, l, c); });
    }
    cv_.notify_one();
}

void MidiOutHost::setMtcRate(int rate) {
    if (!neost::midi::mtc::validRate(rate)) rate = 0;
    std::lock_guard<std::mutex> lk(mtx_);
    mtcRate_.store(rate, std::memory_order_relaxed);
    mtc_.setRate(rate);
}

std::chrono::steady_clock::time_point MidiOutHost::whenFor_(int64_t cycle) const {
    if (!anchored_) return std::chrono::steady_clock::now();
    const double dt = neost::pacing::frameMillis(cycle - anchorCycle_, anchorSpeed_) / 1000.0;
    return anchorHost_ + std::chrono::microseconds(int64_t(dt * 1e6))
         + std::chrono::milliseconds(leadMs_.load(std::memory_order_relaxed));
}

// Un message MTC complet, rangé à SON échéance parmi les octets du ST. Insérer au
// milieu de la file est sans danger : il n'est jamais décodé avec eux (cf. Pending).
void MidiOutHost::injectAt_(const uint8_t* msg, int len, int64_t cycle) {
    if (len <= 0 || len > int(sizeof(Pending::msg))) return;
    Pending p;
    p.when = whenFor_(cycle);
    p.len = uint8_t(len);
    for (int i = 0; i < len; ++i) p.msg[i] = msg[i];
    const auto pos = std::upper_bound(queue_.begin(), queue_.end(), p.when,
        [](const std::chrono::steady_clock::time_point& w, const Pending& q) { return w < q.when; });
    queue_.insert(pos, p);
}

void MidiOutHost::byteAt(uint8_t b, int64_t cycle) {
    std::chrono::steady_clock::time_point when;
    {
        std::lock_guard<std::mutex> lk(mtx_);
        if (!anchored_) { when = std::chrono::steady_clock::now(); }
        else {
            const double dt = double(cycle - anchorCycle_) / neost::pacing::cpuHz();
            when = anchorHost_ + std::chrono::microseconds(int64_t(dt * 1e6))
                 + std::chrono::milliseconds(leadMs_.load(std::memory_order_relaxed));
            // Déjà passé : l'avance n'a pas suffi à absorber le retard de la boucle,
            // l'octet partira sans ordre temporel — c'est la gigue qui revient. On le
            // COMPTE plutôt que de l'ignorer : c'est le témoin qui dit à
            // l'utilisateur qu'il a trop baissé.
            if (when < std::chrono::steady_clock::now())
                lateBytes_.fetch_add(1, std::memory_order_relaxed);
        }
        // MTC : les Quarter Frames dus AVANT cet octet partent avant lui ; un
        // Start/Continue/SPP peut ensuite produire un Full Frame, daté de cet octet.
        const auto inject = [this](const uint8_t* m, int l, int64_t c) { injectAt_(m, l, c); };
        mtc_.setCpuHz(neost::pacing::cpuHz());
        if (mtcRate_.load(std::memory_order_relaxed)) mtc_.advance(cycle, inject);
        // L'ordre des octets est SACRÉ (running status, SysEx) : jamais avant le précédent.
        if (!queue_.empty() && when < queue_.back().when) when = queue_.back().when;
        Pending p;
        p.when = when; p.b = b;
        queue_.push_back(p);
        // Le générateur suit le transport même coupé : l'activer en pleine lecture
        // part alors de la bonne position.
        mtc_.observe(b, cycle, inject);
    }
    cv_.notify_one();
}

void MidiOutHost::setLeadMs(int ms) {
    // 0 = livraison au plus tôt (latence minimale, gigue maximale). Au-delà de
    // 200 ms on ne règle plus une latence, on ajoute un délai : borné.
    leadMs_.store(ms < 0 ? 0 : (ms > 200 ? 200 : ms), std::memory_order_relaxed);
}

void MidiOutHost::workerLoop() {
    std::unique_lock<std::mutex> lk(mtx_);
    while (!stop_) {
        if (queue_.empty()) { cv_.wait(lk); continue; }
        const auto when = queue_.front().when;
        cv_.wait_until(lk, when);
        while (!stop_ && !queue_.empty() && queue_.front().when <= std::chrono::steady_clock::now()) {
            const Pending p = queue_.front();
            queue_.pop_front();
            lk.unlock();
            if (p.len) emit(p.msg, p.len);     // message NeoST (MTC) : déjà complet
            else       parse(p.b);
            lk.lock();
        }
    }
}

bool MidiOutHost::synthAvailable() {
#ifdef __APPLE__
    return true;                        // DLSMusicDevice : rien d'équivalent ailleurs
#else
    return false;
#endif
}

bool MidiOutHost::portAvailable() {
    // winmm est ABSENT de cette liste À DESSEIN : Windows ne sait pas créer un port
    // MIDI virtuel (il y faut un pilote tiers, cf. MidiOutHost.hpp). Les appareils
    // matériels, eux, marchent — c'est destinationsAvailable() qui le dit.
#if defined(__APPLE__) || defined(NEOST_MIDI_ALSA)
    return true;
#else
    return false;
#endif
}

bool MidiOutHost::destinationsAvailable() {
#if defined(__APPLE__) || defined(NEOST_MIDI_ALSA) || defined(NEOST_MIDI_WINMM)
    return true;
#else
    return false;
#endif
}

const char* MidiOutHost::portKindName() {
#if defined(__APPLE__)
    return "CoreMIDI";
#elif defined(NEOST_MIDI_ALSA)
    return "ALSA";
#else
    return "—";
#endif
}

const char* MidiOutHost::backendName() {
#if defined(__APPLE__)
    return "CoreMIDI";
#elif defined(NEOST_MIDI_ALSA)
    return "ALSA";
#elif defined(NEOST_MIDI_WINMM)
    return "winmm";
#else
    return "—";
#endif
}

bool MidiOutHost::available() {
    return synthAvailable() || portAvailable() || destinationsAvailable();
}

// -----------------------------------------------------------------------------
//  Résolution du minuteur système (Windows)
// -----------------------------------------------------------------------------
// Par défaut Windows réveille un thread endormi par tranches de ~15,6 ms. Le
// cadencement de la livraison horodatée (anchor + cycle/CPU_HZ + lead) serait alors
// arrondi à cette tranche : la gigue que tout le mécanisme ci-dessus existe pour
// tuer reviendrait par la fenêtre, à un niveau AUDIBLE (±8 ms sur une note). On
// demande donc 1 ms — mesuré possible ici (timeGetDevCaps : wPeriodMin = 1).
//
// Seulement TANT QU'UNE SORTIE EST OUVERTE : depuis Windows 10 2004 la demande est
// par processus, mais elle coûte quand même de la consommation, et un NeoST qui ne
// fait pas de MIDI n'a aucune raison de la payer.
void MidiOutHost::updateTimerRes_() {
#if defined(NEOST_MIDI_WINMM)
    const bool want = synth_ != nullptr || src_ != 0 || !dests_.empty();
    if (want == timerRaised_) return;
    if (want) { if (::timeBeginPeriod(1) == TIMERR_NOERROR) timerRaised_ = true; }
    else      { ::timeEndPeriod(1); timerRaised_ = false; }
#endif
}

// -----------------------------------------------------------------------------
//  Synthé GM intégré : DLSMusicDevice → DefaultOutput, via un AUGraph.
// -----------------------------------------------------------------------------
bool MidiOutHost::openSynth() {
#ifdef __APPLE__
    if (synth_) return true;
    AUGraph graph = nullptr;
    if (NewAUGraph(&graph) != noErr || !graph) return false;
    AudioComponentDescription synthDesc{kAudioUnitType_MusicDevice, kAudioUnitSubType_DLSSynth,
                                        kAudioUnitManufacturer_Apple, 0, 0};
    AudioComponentDescription outDesc{kAudioUnitType_Output, kAudioUnitSubType_DefaultOutput,
                                      kAudioUnitManufacturer_Apple, 0, 0};
    AUNode synthNode = 0, outNode = 0;
    AudioUnit synthUnit = nullptr;
    if (AUGraphAddNode(graph, &synthDesc, &synthNode) != noErr ||
        AUGraphAddNode(graph, &outDesc, &outNode) != noErr ||
        AUGraphOpen(graph) != noErr ||
        AUGraphConnectNodeInput(graph, synthNode, 0, outNode, 0) != noErr ||
        AUGraphNodeInfo(graph, synthNode, nullptr, &synthUnit) != noErr ||
        AUGraphInitialize(graph) != noErr ||
        AUGraphStart(graph) != noErr) {
        std::fprintf(stderr, "[midi-out] built-in GM synth unavailable\n");
        DisposeAUGraph(graph);
        return false;
    }
    {
        // Publication sous outMtx_ : le fil de livraison lit synth_ sous ce verrou (emit).
        std::lock_guard<std::mutex> lk(outMtx_);
        graph_ = graph;
        synth_ = synthUnit;
    }
    std::fprintf(stderr, "[midi-out] built-in General MIDI synth started\n");
    return true;
#else
    return false;
#endif
}

void MidiOutHost::closeSynth() {
#ifdef __APPLE__
    std::lock_guard<std::mutex> lk(outMtx_);
    if (!graph_) return;
    AUGraph graph = static_cast<AUGraph>(graph_);
    AUGraphStop(graph);
    AUGraphUninitialize(graph);
    DisposeAUGraph(graph);
    graph_ = nullptr;
    synth_ = nullptr;
#endif
}

// -----------------------------------------------------------------------------
//  Ressources partagées entre le port virtuel (b) et la destination matérielle (c)
//
//  macOS : un MIDIClientRef sert les deux (source virtuelle ET port de sortie).
//  ALSA  : les deux passent par UN port séquenceur — la destination matérielle est
//  un ABONNEMENT de ce port (snd_seq_connect_to), exactement ce que fait aconnect.
//  Conséquence assumée : choisir une destination sous Linux fait exister le port
//  « NeoST MIDI OUT » même si la case du port virtuel est décochée. Sans port
//  source, il n'y aurait rien à abonner.
//
//  ⚠ Les fonctions publiques prennent outMtx_ et les helpers le supposent DÉJÀ pris
//  (pas de verrou récursif en C++ sans std::recursive_mutex). panic() passe par
//  emit(), qui verrouille : ne jamais l'appeler le verrou en main.
// -----------------------------------------------------------------------------
bool MidiOutHost::ensurePort_() {
#if defined(NEOST_MIDI_ALSA)
    if (seq_) return true;
    snd_seq_t* seq = nullptr;
    if (snd_seq_open(&seq, "default", SND_SEQ_OPEN_DUPLEX, 0) < 0) {
        std::fprintf(stderr, "[midi-out] ALSA sequencer unavailable\n");
        return false;
    }
    snd_seq_set_client_name(seq, "NeoST");
    // Port en LECTURE et souscriptible : c'est une SOURCE, les synthés s'y abonnent
    // (aconnect, qjackctl, l'onglet MIDI de Qsynth…). Type APPLICATION pour que les
    // gestionnaires de connexions le rangent au bon endroit.
    const int port = snd_seq_create_simple_port(
        seq, "NeoST MIDI OUT",
        SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ,
        SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
    if (port < 0) {
        snd_seq_close(seq);
        std::fprintf(stderr, "[midi-out] cannot create the ALSA port\n");
        return false;
    }
    // L'encodeur convertit le FLUX d'octets en événements du séquenceur — il gère
    // running status et SysEx, qu'on n'a donc pas à réimplémenter ici. 4 Ko : de quoi
    // contenir un dump de patch (les SysEx du parseur sont bornés plus haut).
    snd_midi_event_t* enc = nullptr;
    if (snd_midi_event_new(65536, &enc) < 0) {   // = Parser::kMaxSysex
        snd_seq_delete_simple_port(seq, port); snd_seq_close(seq);
        return false;
    }
    snd_midi_event_no_status(enc, 1);   // pas de running status en sortie : chaque
                                        // événement du séquenceur est autonome
    seq_ = seq; enc_ = enc; src_ = uint32_t(port) + 1;   // +1 : 0 signifie « fermé »
    return true;
#elif defined(__APPLE__)
    if (client_) return true;
    MIDIClientRef client = 0;
    if (const OSStatus st = MIDIClientCreate(CFSTR("NeoST"), nullptr, nullptr, &client); st != noErr) {
        // Muet jusqu'ici : le port « tombait » à 0 dans neost.cfg sans un mot. Cas vu :
        // process sandboxé sans accès au serveur CoreMIDI (MIDIServer) → -10844/… .
        std::fprintf(stderr, "[midi-out] MIDIClientCreate failed (OSStatus %d): no CoreMIDI "
                     "access from this process?\n", int(st));
        return false;
    }
    client_ = client;
    return true;
#elif defined(NEOST_MIDI_WINMM)
    // Rien à partager sous winmm : chaque appareil s'ouvre pour lui-même
    // (midiOutOpen), et il n'y a pas de port virtuel dont il faudrait se soucier.
    return true;
#else
    return false;
#endif
}

// Ne détruit QUE ce que plus personne n'utilise : le port virtuel et la destination
// se partagent ces ressources, et fermer l'un ne doit pas couper l'autre.
void MidiOutHost::releasePort_() {
#if defined(NEOST_MIDI_ALSA)
    if (userPort_ || !dests_.empty()) return;
    if (enc_) { snd_midi_event_free(static_cast<snd_midi_event_t*>(enc_)); enc_ = nullptr; }
    if (seq_) {
        if (src_) snd_seq_delete_simple_port(static_cast<snd_seq_t*>(seq_), int(src_) - 1);
        snd_seq_close(static_cast<snd_seq_t*>(seq_)); seq_ = nullptr;
    }
    src_ = 0;
#elif defined(__APPLE__)
    if (src_ || !dests_.empty() || outPort_) return;
    if (client_) { MIDIClientDispose(client_); client_ = 0; }
#endif
}

// -----------------------------------------------------------------------------
//  Port MIDI virtuel : les autres applications le voient comme une SOURCE.
// -----------------------------------------------------------------------------
bool MidiOutHost::openVirtualPort() {
#if defined(NEOST_MIDI_ALSA)
    std::lock_guard<std::mutex> lk(outMtx_);
    if (!ensurePort_()) return false;
    userPort_ = true;
    std::fprintf(stderr, "[midi-out] ALSA port \"NeoST MIDI OUT\" open — connect a synth to it\n");
    return true;
#elif defined(__APPLE__)
    std::lock_guard<std::mutex> lk(outMtx_);
    if (src_) { userPort_ = true; return true; }
    if (!ensurePort_()) return false;
    MIDIEndpointRef src = 0;
    if (MIDISourceCreate(client_, CFSTR("NeoST MIDI OUT"), &src) != noErr) {
        releasePort_();
        std::fprintf(stderr, "[midi-out] cannot create the CoreMIDI virtual source\n");
        return false;
    }
    src_ = src;
    userPort_ = true;
    std::fprintf(stderr, "[midi-out] CoreMIDI virtual source \"NeoST MIDI OUT\" created\n");
    return true;
#else
    return false;
#endif
}

void MidiOutHost::closeVirtualPort() {
    std::lock_guard<std::mutex> lk(outMtx_);
    userPort_ = false;
#if defined(NEOST_MIDI_ALSA)
    // Rien à détruire ici : sous ALSA le port EST la ressource partagée, et
    // releasePort_ ne le supprime que si la destination ne s'en sert plus.
#elif defined(__APPLE__)
    if (src_) { MIDIEndpointDispose(src_); src_ = 0; }
#endif
    releasePort_();
}

// -----------------------------------------------------------------------------
//  Destination MATÉRIELLE : le MIDI OUT du ST entre dans l'appareil branché.
// -----------------------------------------------------------------------------
#if defined(__APPLE__) && !defined(NEOST_MIDI_ALSA)
namespace {
// Nom AFFICHÉ (celui d'Audio MIDI Setup, « Circuit Tracks MIDI ») plutôt que le nom
// brut du port : c'est celui que l'utilisateur lit sur sa machine, donc le seul qu'il
// puisse reconnaître dans une liste.
// kMIDIPropertyUniqueID : STABLE d'un branchement à l'autre, contrairement à l'index.
// C'est le seul critère qui sépare deux appareils du même modèle.
std::string uniqueId(MIDIObjectRef obj) {
    SInt32 uid = 0;
    if (MIDIObjectGetIntegerProperty(obj, kMIDIPropertyUniqueID, &uid) != noErr) return {};
    return std::to_string(long(uid));
}

std::string displayName(MIDIObjectRef obj) {
    CFStringRef cf = nullptr;
    if (MIDIObjectGetStringProperty(obj, kMIDIPropertyDisplayName, &cf) != noErr || !cf) return {};
    char buf[256] = {0};
    const bool ok = CFStringGetCString(cf, buf, sizeof buf, kCFStringEncodingUTF8);
    CFRelease(cf);
    return ok ? std::string(buf) : std::string();
}
} // namespace
#endif

std::vector<neost::midi::Endpoint> MidiOutHost::destinations() {
    std::vector<neost::midi::Endpoint> out;
#if defined(NEOST_MIDI_ALSA)
    // Une DESTINATION s'écrit et se laisse abonner : WRITE | SUBS_WRITE. Identifiant
    // tiré de l'adresse de la carte (cf. MidiAlsa.hpp), vide pour un client logiciel :
    // l'appariement retombe alors sur le nom + « jamais deux fois le même point ».
    out = neost::midi::alsa::endpoints(neost::midi::alsa::enumerate(
        SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_WRITE));
#elif defined(__APPLE__)
    const ItemCount n = MIDIGetNumberOfDestinations();
    for (ItemCount i = 0; i < n; ++i) {
        const MIDIEndpointRef e = MIDIGetDestination(i);
        std::string nm = displayName(e);
        if (!nm.empty()) out.push_back({std::move(nm), uniqueId(e), std::uintptr_t(e)});
    }
#elif defined(NEOST_MIDI_WINMM)
    // Tout ce que winmm expose, y compris « Microsoft GS Wavetable Synth » (le
    // General MIDI de Windows, présent partout) et le port d'un pilote loopMIDI —
    // qui est, sous Windows, la seule façon d'avoir l'équivalent du port virtuel.
    for (const auto& d : neost::midi::winmm::outputs()) out.push_back(d.ep);
#endif
    return out;
}

std::size_t MidiOutHost::setDestinations(const std::vector<Dest>& want) {
    if (want.empty()) { closeDestinations(); failed_.clear(); return 0; }

    // Appariement AVANT toute ouverture : identifiant d'abord, nom ensuite, et jamais
    // deux fois le même point de terminaison (cf. MidiEndpoint.hpp). C'est ce qui
    // permet à deux appareils du même modèle d'être ouverts chacun sur le sien.
    const auto have = destinations();
    std::vector<neost::midi::Wanted> keys;
    keys.reserve(want.size());
    for (const Dest& w : want) keys.push_back({w.name, w.uid});
    const std::vector<int> pick = neost::midi::matchEndpoints(keys, have);
    const auto open = openEndpoints();

    std::lock_guard<std::mutex> lk(outMtx_);
    if (!ensurePort_()) return dests_.size();

    // Ce qui est déjà ouvert et toujours voulu RESTE ouvert (cf. keepOpen) ; seul le
    // reste se ferme, et lui seul reçoit la panique.
    std::vector<OpenDest> old;
    old.swap(dests_);
    const auto settle = [&](const std::vector<int>& keep) {
        std::vector<bool> kept(old.size(), false);
        for (std::size_t w = 0; w < keep.size(); ++w)
            if (keep[w] >= 0) {
                kept[std::size_t(keep[w])] = true;
                // Canaux retirés à une ligne gardée : leurs notes tenues resteraient.
                OpenDest& d = old[std::size_t(keep[w])];
                if (d.channels != want[w].channels) panicTo_(d);
            }
        for (std::size_t o = 0; o < old.size(); ++o)
            if (!kept[o]) closeDest_(old[o]);
    };
    // Un échec d'ouverture se dit une fois, pas à chaque re-tentative (1 Hz).
    std::vector<std::string> failed;
    const auto firstFailure = [&](const neost::midi::Endpoint& ep) {
        failed.push_back(ep.name + '\n' + ep.uid);
        return std::find(failed_.begin(), failed_.end(), failed.back()) == failed_.end();
    };
#if defined(NEOST_MIDI_ALSA)
    // Appariement refait sur la session du port : l'index rendu désigne directement
    // client et port (cf. MidiAlsa.hpp ; `pick` sert aux autres backends).
    (void)firstFailure;
    const auto ports = neost::midi::alsa::enumerate(
        static_cast<snd_seq_t*>(seq_), SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_WRITE);
    const auto eps = neost::midi::alsa::endpoints(ports);
    const std::vector<int> pickA = neost::midi::matchEndpoints(keys, eps);
    const std::vector<int> keep = neost::midi::keepOpen(pickA, eps, open);
    settle(keep);
    for (std::size_t w = 0; w < want.size(); ++w) {
        if (pickA[w] < 0) continue;               // absent : l'appelant re-tentera
        const auto& pt = ports[std::size_t(pickA[w])];
        dests_.push_back({pt.ep.name, want[w].channels,
                          (uint32_t(pt.client) << 8 | uint32_t(pt.port)) + 1, pt.ep.uid, w});
        if (keep[w] >= 0) continue;               // déjà annoncé
        std::fprintf(stderr, "[midi-out] MIDI OUT -> \"%s\" (ALSA %d:%d%s%s) channels $%04X\n",
                     pt.ep.name.c_str(), pt.client, pt.port,
                     pt.ep.uid.empty() ? "" : ", uid ", pt.ep.uid.c_str(),
                     unsigned(want[w].channels));
        if (!want[w].uid.empty() && !pt.ep.uid.empty() && pt.ep.uid != want[w].uid)
            std::fprintf(stderr, "[midi-out] note: \"%s\" opened by NAME — its unique id "
                         "differs (configured %s, found %s): other USB port, or "
                         "same-model replacement?\n",
                         pt.ep.name.c_str(), want[w].uid.c_str(), pt.ep.uid.c_str());
    }
#elif defined(__APPLE__)
    (void)firstFailure;
    const std::vector<int> keep = neost::midi::keepOpen(pick, have, open);
    settle(keep);
    if (!outPort_) {
        MIDIPortRef port = 0;
        if (MIDIOutputPortCreate(client_, CFSTR("NeoST OUT"), &port) != noErr) {
            releasePort_();
            std::fprintf(stderr, "[midi-out] cannot create the CoreMIDI output port\n");
            return 0;
        }
        outPort_ = port;
    }
    const ItemCount n = MIDIGetNumberOfDestinations();
    for (std::size_t w = 0; w < want.size(); ++w) {
        if (pick[w] < 0) continue;                // débranché : l'appelant re-tentera
        // pick[] indexe la liste rendue par destinations(), construite dans le MÊME
        // ordre que MIDIGetDestination — mais en sautant les noms vides. On retrouve
        // donc le point par son identifiant, seul lien fiable entre les deux listes.
        // Un appareil rebranché entre deux relevés a une référence neuve : sa ligne
        // n'est pas gardée (cf. Endpoint::handle) et se rouvre ici.
        const auto& ep = have[std::size_t(pick[w])];
        MIDIEndpointRef found = 0;
        for (ItemCount i = 0; i < n; ++i) {
            const MIDIEndpointRef e = MIDIGetDestination(i);
            if (uniqueId(e) == ep.uid && displayName(e) == ep.name) { found = e; break; }
        }
        if (!found) continue;
        dests_.push_back({ep.name, want[w].channels, found, ep.uid, w});
        if (keep[w] >= 0) continue;               // déjà annoncé
        std::fprintf(stderr, "[midi-out] MIDI OUT -> \"%s\" (CoreMIDI uid %s) channels $%04X\n",
                     ep.name.c_str(), ep.uid.c_str(), unsigned(want[w].channels));
        // Repli par NOM assumé, mais plus en silence (cf. le même avis côté entrée) :
        // le masque de canaux de cette ligne pilote un appareil qui n'est PAS celui
        // que la config désigne par son identifiant.
        if (!want[w].uid.empty() && !ep.uid.empty() && ep.uid != want[w].uid)
            std::fprintf(stderr, "[midi-out] note: \"%s\" opened by NAME — its unique id "
                         "differs (configured %s, found %s): same-model replacement?\n",
                         ep.name.c_str(), want[w].uid.c_str(), ep.uid.c_str());
    }
#elif defined(NEOST_MIDI_WINMM)
    // Ré-énumération : `have` a servi à l'appariement, mais un appareil a pu partir
    // depuis (branchement à chaud), et l'identifiant winmm n'est pas l'index de la
    // liste. reFind vérifie (identifiant, nom) avant d'ouvrir quoi que ce soit.
    const std::vector<int> keep = neost::midi::keepOpen(pick, have, open);
    settle(keep);
    const auto devs = neost::midi::winmm::outputs();
    for (std::size_t w = 0; w < want.size(); ++w) {
        if (pick[w] < 0) continue;                // absent : l'appelant re-tentera
        const auto& ep = have[std::size_t(pick[w])];
        if (keep[w] >= 0) {                       // déjà ouvert : le handle reste
            dests_.push_back({ep.name, want[w].channels, old[std::size_t(keep[w])].ep, ep.uid, w});
            continue;
        }
        const int idx = neost::midi::winmm::reFind(devs, ep, pick[w]);
        if (idx < 0) continue;
        HMIDIOUT h = nullptr;
        const MMRESULT r = ::midiOutOpen(&h, devs[std::size_t(idx)].id, 0, 0, CALLBACK_NULL);
        if (r != MMSYSERR_NOERROR || !h) {
            // Jamais en silence : sous Windows le port est EXCLUSIF, et l'échec le
            // plus fréquent (« un DAW le tient déjà ») est invisible autrement — la
            // case reste cochée dans l'interface et rien ne sort.
            if (firstFailure(ep))
                std::fprintf(stderr, "[midi-out] cannot open \"%s\": %s\n",
                             ep.name.c_str(), neost::midi::winmm::errorText(r));
            continue;
        }
        dests_.push_back({ep.name, want[w].channels, reinterpret_cast<uintptr_t>(h), ep.uid, w});
        std::fprintf(stderr, "[midi-out] MIDI OUT -> \"%s\" (winmm #%u%s%s) channels $%04X\n",
                     ep.name.c_str(), unsigned(devs[std::size_t(idx)].id),
                     ep.uid.empty() ? "" : ", uid ", ep.uid.c_str(), unsigned(want[w].channels));
        // Même avis qu'ailleurs : le masque de canaux de cette ligne pilote un
        // appareil qui n'est pas celui que la config désigne. Sous Windows ce cas
        // arrive aussi quand on a simplement changé de prise USB (l'identifiant
        // porte le chemin physique, cf. MidiWinmm.hpp) — d'où le « ? ».
        if (!want[w].uid.empty() && !ep.uid.empty() && ep.uid != want[w].uid)
            std::fprintf(stderr, "[midi-out] note: \"%s\" opened by NAME — its unique id "
                         "differs (configured %s, found %s): other USB port, or "
                         "same-model replacement?\n",
                         ep.name.c_str(), want[w].uid.c_str(), ep.uid.c_str());
    }
#else
    (void)pick; (void)open; (void)settle; (void)firstFailure;
#endif
    failed_ = std::move(failed);
    if (dests_.empty()) releasePort_();
    updateTimerRes_();
    return dests_.size();
}

// Une note tenue au moment de la coupure resterait tenue POUR TOUJOURS dans un appareil
// matériel : il n'a aucune raison de la relâcher. La panique part vers LUI seul.
void MidiOutHost::panicTo_(const OpenDest& d) {
    for (int ch = 0; ch < 16; ++ch)
        for (const uint8_t cc : kPanicCc) {
            const uint8_t msg[3] = {uint8_t(0xB0 | ch), cc, 0};
            sendTo(d, msg, 3);
        }
}

void MidiOutHost::closeDest_(const OpenDest& d) {
    panicTo_(d);
#if defined(NEOST_MIDI_WINMM)
    // Ordre imposé par winmm : reset (coupe les notes tenues ET rend les tampons SysEx
    // en vol, marqués MHDR_DONE) → unprepare → close. Désarmer APRÈS la fermeture
    // échouerait sur un handle mort, et fermer AVANT le désarmement rendrait
    // MIDIERR_STILLPLAYING. Les SysEx en vol des AUTRES appareils ne sont pas touchés.
    if (HMIDIOUT h = reinterpret_cast<HMIDIOUT>(d.ep)) {
        ::midiOutReset(h);
        reapSysEx_(d.ep);
        ::midiOutClose(h);
    }
#endif
}

void MidiOutHost::closeDestinations() {
    std::lock_guard<std::mutex> lk(outMtx_);
    for (const auto& d : dests_) closeDest_(d);
    dests_.clear();
#if defined(__APPLE__) && !defined(NEOST_MIDI_ALSA)
    if (outPort_) { MIDIPortDispose(outPort_); outPort_ = 0; }
#endif
    releasePort_();
    updateTimerRes_();
}

std::vector<neost::midi::OpenEndpoint> MidiOutHost::openEndpoints() const {
    std::vector<neost::midi::OpenEndpoint> out;
    out.reserve(dests_.size());
    for (const auto& d : dests_) {
#if defined(NEOST_MIDI_WINMM)
        out.push_back({d.name, d.uid, d.configIndex});   // HMIDIOUT : rien à comparer à l'énumération
#else
        out.push_back({d.name, d.uid, d.configIndex, d.ep});
#endif
    }
    return out;
}

std::vector<MidiOutHost::Dest> MidiOutHost::openDestinations() const {
    std::vector<Dest> out;
    out.reserve(dests_.size());
    for (const auto& d : dests_) out.push_back({d.name, d.channels, d.uid});
    return out;
}

// -----------------------------------------------------------------------------
//  Octets → messages (décodeur partagé, cf. MidiMessageParser.hpp)
// -----------------------------------------------------------------------------
void MidiOutHost::byte(uint8_t b) { parse(b); }

void MidiOutHost::parse(uint8_t b) {
    // NEOST_MIDIOUT_TRACE=1 : horodatage HÔTE (ms) de chaque octet livré — à croiser
    // avec NEOST_MIDI_TRACE (cycles ST) pour juger la cadence de livraison.
    static const bool trace = std::getenv("NEOST_MIDIOUT_TRACE") != nullptr;
    if (trace) {
        static const auto t0 = std::chrono::steady_clock::now();
        std::fprintf(stderr, "[midi-out] %.1f %02X\n",
                     std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(), b);
    }
    parser_.byte(b, [this](const uint8_t* msg, int len) { emit(msg, len); });
}

// -----------------------------------------------------------------------------
//  Panique MIDI
// -----------------------------------------------------------------------------
// Un synthé ne relâche JAMAIS une note de lui-même : si l'on coupe la sortie, qu'on
// remet la machine à zéro ou que le programme ST plante pendant un accord, les notes
// tiennent indéfiniment. On envoie donc la séquence standard sur les 16 canaux.
// kPanicCc, ordre voulu : All Sound Off coupe même les résonances, Reset All Controllers remet
// molette et pédale à zéro (une pédale de sustain restée enfoncée retiendrait les
// notes malgré All Notes Off), All Notes Off termine.
void MidiOutHost::panic() {
    for (int ch = 0; ch < 16; ++ch)
        for (const uint8_t cc : kPanicCc) {
            const uint8_t msg[3] = {uint8_t(0xB0 | ch), cc, 0};
            emit(msg, 3);
        }
    // Le décodeur du flux ST n'est PAS repris à zéro (jusqu'au 2026-12-03, il l'était, de
    // crainte qu'un SysEx interrompu ne laisse l'analyse au milieu d'un message). La
    // panique n'interrompt rien : chaque message passe par emit(), complet, sous outMtx_,
    // et le décodeur n'émet lui aussi que des messages complets sous ce même verrou. Un
    // SysEx en cours de réception n'a encore RIEN envoyé, il partira entier à son $F7. La
    // remise à zéro, elle, perdait ce SysEx et le running status du programme : jusqu'à
    // cinq messages de voix avalés à chaque panique, donc au besoin leurs Note Off.
}

// -----------------------------------------------------------------------------
//  SysEx sous winmm : confié au pilote, récolté plus tard
// -----------------------------------------------------------------------------
void MidiOutHost::sendSysEx_(uintptr_t handle, const uint8_t* msg, int len) {
#if defined(NEOST_MIDI_WINMM)
    if (!sysex_) sysex_ = new SysExJobs();
    auto* jobs = static_cast<SysExJobs*>(sysex_);
    reapSysEx_(0);
    // Garde-fou : un flux ST déréglé (ou un programme qui inonde de dumps) ne doit
    // pas faire grossir cette file sans fin. 32 messages en vol, c'est déjà bien
    // au-delà de ce qu'un câble MIDI peut porter — au-delà on jette, comme le
    // tampon d'entrée jette un message neuf quand il sature.
    if (jobs->size() >= 32) return;
    auto job = std::make_unique<SysExJob>();
    job->h = reinterpret_cast<HMIDIOUT>(handle);
    job->buf.assign(msg, msg + len);
    job->hdr.lpData = reinterpret_cast<LPSTR>(job->buf.data());
    job->hdr.dwBufferLength = DWORD(job->buf.size());
    job->hdr.dwBytesRecorded = DWORD(job->buf.size());
    if (::midiOutPrepareHeader(job->h, &job->hdr, sizeof(MIDIHDR)) != MMSYSERR_NOERROR) return;
    if (::midiOutLongMsg(job->h, &job->hdr, sizeof(MIDIHDR)) != MMSYSERR_NOERROR) {
        ::midiOutUnprepareHeader(job->h, &job->hdr, sizeof(MIDIHDR));
        return;
    }
    jobs->push_back(std::move(job));
#else
    (void)handle; (void)msg; (void)len;
#endif
}

void MidiOutHost::reapSysEx_(uintptr_t closing) {
#if defined(NEOST_MIDI_WINMM)
    if (!sysex_) return;
    auto* jobs = static_cast<SysExJobs*>(sysex_);
    for (std::size_t i = 0; i < jobs->size();) {
        SysExJob& j = *(*jobs)[i];
        // MHDR_DONE : le pilote a fini d'émettre, l'en-tête et le tampon nous
        // reviennent. `closing` sert la fermeture d'UN appareil, où midiOutReset l'a
        // déjà posé.
        if ((closing && j.h == reinterpret_cast<HMIDIOUT>(closing)) || (j.hdr.dwFlags & MHDR_DONE)) {
            ::midiOutUnprepareHeader(j.h, &j.hdr, sizeof(MIDIHDR));
            jobs->erase(jobs->begin() + std::ptrdiff_t(i));
        } else ++i;
    }
    if (closing && jobs->empty()) { delete jobs; sysex_ = nullptr; }
#else
    (void)closing;
#endif
}

void MidiOutHost::sendTo(const OpenDest& d, const uint8_t* msg, int len) {
#if defined(NEOST_MIDI_ALSA)
    if (!seq_ || !enc_ || !src_) return;
    snd_seq_event_t ev;
    snd_seq_ev_clear(&ev);
    snd_seq_ev_set_source(&ev, int(src_) - 1);
    // Adressage EXPLICITE (pas set_subs) : un abonné recevrait tout le flux, ce qui
    // interdirait le filtrage par canal qui fait tout l'intérêt de l'aiguillage.
    snd_seq_ev_set_dest(&ev, int((d.ep - 1) >> 8), int((d.ep - 1) & 0xFF));
    snd_seq_ev_set_direct(&ev);          // pas de file : on est déjà horodaté en amont
    if (snd_midi_event_encode(static_cast<snd_midi_event_t*>(enc_), msg, len, &ev) > 0
        && ev.type != SND_SEQ_EVENT_NONE)
        snd_seq_event_output_direct(static_cast<snd_seq_t*>(seq_), &ev);
#elif defined(__APPLE__)
    if (!outPort_) return;
    alignas(MIDIPacketList) uint8_t buf[65536 + 64];   // = Parser::kMaxSysex + en-tête
    MIDIPacketList* list = reinterpret_cast<MIDIPacketList*>(buf);
    MIDIPacket* pkt = MIDIPacketListInit(list);
    pkt = MIDIPacketListAdd(list, sizeof buf, pkt, 0, ByteCount(len), msg);
    if (pkt) MIDISend(outPort_, d.ep, list);
#elif defined(NEOST_MIDI_WINMM)
    HMIDIOUT h = reinterpret_cast<HMIDIOUT>(d.ep);
    if (!h) return;
    // Un message COURT part empaqueté dans un mot : statut en octet de poids faible,
    // puis les données. Tout le reste ($F0…$F7, et par prudence ce qui dépasse trois
    // octets) passe par le chemin long.
    if (msg[0] == 0xF0 || len > 3) { sendSysEx_(d.ep, msg, len); return; }
    DWORD packed = DWORD(msg[0]);
    if (len > 1) packed |= DWORD(msg[1]) << 8;
    if (len > 2) packed |= DWORD(msg[2]) << 16;
    ::midiOutShortMsg(h, packed);
#else
    (void)d; (void)msg; (void)len;
#endif
}

void MidiOutHost::emit(const uint8_t* msg, int len) {
    if (len <= 0) return;
    std::lock_guard<std::mutex> lk(outMtx_);
    // winmm : rendre au passage les tampons SysEx que le pilote a fini d'émettre —
    // un simple test de pointeur quand il n'y en a jamais eu.
    if (sysex_) reapSysEx_(0);

    // AIGUILLAGE. Un message de VOIE ($80-$EF) porte son canal dans le quartet bas et
    // ne part que vers les destinations qui l'écoutent. Les messages SYSTÈME
    // ($F0-$FF : horloge, start/stop, SysEx) n'ont pas de canal et vont à TOUTES :
    // les filtrer désynchroniserait le studio.
    const bool voice = msg[0] >= 0x80 && msg[0] < 0xF0;
    const int  ch    = voice ? (msg[0] & 0x0F) : -1;
    for (const auto& d : dests_)
        if (ch < 0 || ((d.channels >> ch) & 1)) sendTo(d, msg, len);

    // Le synthé intégré et le port virtuel reçoivent le flux ENTIER : ce ne sont pas
    // des appareils d'un studio à aiguiller, mais des sorties générales (un DAW
    // abonné au port virtuel fait son propre tri).
#if defined(NEOST_MIDI_ALSA)
    if (seq_ && enc_ && src_ && userPort_) {
        snd_seq_event_t ev;
        snd_seq_ev_clear(&ev);
        snd_seq_ev_set_source(&ev, int(src_) - 1);
        snd_seq_ev_set_subs(&ev);        // vers les abonnés du port virtuel
        snd_seq_ev_set_direct(&ev);
        if (snd_midi_event_encode(static_cast<snd_midi_event_t*>(enc_), msg, len, &ev) > 0
            && ev.type != SND_SEQ_EVENT_NONE)
            snd_seq_event_output_direct(static_cast<snd_seq_t*>(seq_), &ev);
    }
#elif defined(__APPLE__)
    if (synth_ && len <= 3 && msg[0] < 0xF0)
        MusicDeviceMIDIEvent(static_cast<AudioUnit>(synth_), msg[0], len > 1 ? msg[1] : 0,
                             len > 2 ? msg[2] : 0, 0);
    if (src_) {
        alignas(MIDIPacketList) uint8_t buf[65536 + 64];   // = Parser::kMaxSysex + en-tête
        MIDIPacketList* list = reinterpret_cast<MIDIPacketList*>(buf);
        MIDIPacket* pkt = MIDIPacketListInit(list);
        pkt = MIDIPacketListAdd(list, sizeof buf, pkt, 0, ByteCount(len), msg);
        if (pkt) MIDIReceived(src_, list);
    }
#endif
}
