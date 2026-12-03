// =============================================================================
//  MidiInHost.cpp — cf. MidiInHost.hpp. API C de CoreMIDI / ALSA, pas d'Objective-C.
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "audio/MidiInHost.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>

#if defined(NEOST_MIDI_ALSA)
#include <alsa/asoundlib.h>
#include <poll.h>
#include "audio/MidiAlsa.hpp"
#endif

#ifdef __APPLE__
#include <CoreMIDI/CoreMIDI.h>
#endif

#if defined(NEOST_MIDI_WINMM)
#include "audio/MidiWinmm.hpp"      // tire windows.h + mmsystem.h
#include <memory>

namespace {
// Tampons de réception SysEx d'UN appareil. Quatre suffisent : le pilote les remplit
// à tour de rôle et on les ré-arme aussitôt lus, à 31250 bauds il n'y a pas de course
// à gagner. 1 Ko chacun, et un SysEx plus long arrive simplement en plusieurs
// morceaux — le décodeur de la source le recolle (c'est tout son travail).
constexpr int  kSysExBuffers = 4;
constexpr int  kSysExBufSize = 1024;
struct InBuffer {
    MIDIHDR hdr{};
    std::vector<char> data = std::vector<char>(kSysExBufSize, 0);
};
using InBuffers = std::vector<std::unique_ptr<InBuffer>>;
} // namespace
#endif

MidiInHost::~MidiInHost() { close(); }

bool MidiInHost::available() {
#if defined(__APPLE__) || defined(NEOST_MIDI_ALSA) || defined(NEOST_MIDI_WINMM)
    return true;
#else
    return false;
#endif
}

// -----------------------------------------------------------------------------
//  Fusion : octets d'une source → messages → file commune
// -----------------------------------------------------------------------------
void MidiInHost::feed(Device& d, const uint8_t* data, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i)
        d.parser.byte(data[i], [this, &d](const uint8_t* msg, int len) {
            emitMessage(d, msg, len);
        });
}

void MidiInHost::emitMessage(Device& d, const uint8_t* msg, int len) {
    // CANALISATION puis ZONES (cf. MidiZones.hpp) : le quartet de canal des messages
    // de VOIE ($80-$EF) est réécrit, et une source découpée en zones peut rendre
    // plusieurs messages pour un seul (superposition) ou aucun (note hors zone). Les
    // messages système ($F0-$FF) n'ont pas de canal et passent intacts — y toucher
    // casserait horloge, SysEx et start/stop.
    neost::midi::routeVoice(msg, len, d.forceChannel, d.zones,
                            [this](const uint8_t* m, int l) { enqueue(m, l); });
}

void MidiInHost::enqueue(const uint8_t* msg, int len) {
    if (len <= 0) return;
    const uint8_t head = msg[0];
    std::lock_guard<std::mutex> lk(mtx_);
    // Running status : on ne réécrit le statut que s'il a CHANGÉ dans le flux
    // fusionné. Une source seule garde donc son running status (le flux ne
    // grossit pas) ; deux sources qui alternent le voient réinséré — sans quoi
    // les données de l'une seraient lues sous le statut de l'autre.
    // Le statut tu est pourtant rappelé de loin en loin. Le ST qui n'a pas entendu le
    // premier — reset de la machine, programme lancé après, octet perdu sur overrun —
    // ne comprend plus AUCUN message : un clavier qui relâche en Note On vélocité 0
    // n'en change jamais, il restait sourd pour de bon (800 octets, zéro statut, 2026-12-03).
    // [E] Le rappel est l'usage des émetteurs MIDI ; seuils choisis : un octet de plus
    // tous les seize messages (2 % du débit), et un statut entier après un silence.
    const bool voice = head >= 0x80 && head < 0xF0;
    const int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    const bool refresh = omitted_ >= kStatusRefresh || nowMs - lastEnqueueMs_ >= kStatusIdleMs;
    const bool omitStatus = voice && head == lastStatus_ && len > 1 && !refresh;
    const std::size_t need = omitStatus ? std::size_t(len - 1) : std::size_t(len);

    // Saturé : c'est le MESSAGE NEUF ENTIER qui tombe. Jeter un fragment
    // laisserait des octets orphelins dans le flux — le pire des deux maux, et
    // c'est aussi la règle du 6850 en overrun (garder l'ancien, cf. MidiAcia).
    // … sauf un message SEUL plus long que le tampon, file vide : un SysEx (dump de
    // patches) dépasse couramment kMaxJitter et était jeté EN ENTIER, même sans aucune
    // saturation — il n'atteignait jamais le ST. La file ne grossit pas pour autant :
    // le message suivant attendra qu'elle se vide.
    if (jitter_.size() + need > kMaxJitter && !jitter_.empty()) {
        dropped_.fetch_add(uint64_t(len), std::memory_order_relaxed);
        return;
    }
    if (!omitStatus) jitter_.push_back(head);
    for (int i = 1; i < len; ++i) jitter_.push_back(msg[i]);
    if (voice) { omitted_ = omitStatus ? omitted_ + 1 : 0; lastEnqueueMs_ = nowMs; }

    // Suivi du running status du flux : seuls les messages de VOIE l'établissent ;
    // le système commun ($F0-$F7) l'ANNULE ; le temps réel ($F8-$FF) le laisse
    // intact — c'est précisément pour ça qu'il peut tomber n'importe où.
    if (voice)             lastStatus_ = head;
    else if (head < 0xF8)  lastStatus_ = 0;

    pending_.store(jitter_.size(), std::memory_order_relaxed);
}

bool MidiInHost::tryPop(uint8_t& out) {
    // Chemin rapide sans verrou : l'ACIA appelle 3125 fois par seconde et repart
    // presque toujours les mains vides.
    if (pending_.load(std::memory_order_relaxed) == 0) return false;
    std::lock_guard<std::mutex> lk(mtx_);
    if (jitter_.empty()) return false;
    out = jitter_.front();
    jitter_.pop_front();
    pending_.store(jitter_.size(), std::memory_order_relaxed);
    delivered_.fetch_add(1, std::memory_order_relaxed);
    return true;
}

MidiInHost::Device* MidiInHost::deviceForTest(int slot, int forceChannel,
                                              const std::vector<neost::midi::KeyZone>& zones) {
    while (int(devices_.size()) <= slot) {
        auto d = std::make_unique<Device>();
        d->owner = this;
        d->configIndex = devices_.size();
        d->name = "test:" + std::to_string(devices_.size());
        devices_.push_back(std::move(d));
    }
    devices_[std::size_t(slot)]->forceChannel = forceChannel;
    devices_[std::size_t(slot)]->zones = zones;
    return devices_[std::size_t(slot)].get();
}

void MidiInHost::pushForTest(int slot, const uint8_t* data, std::size_t n, int forceChannel,
                             const std::vector<neost::midi::KeyZone>& zones) {
    feed(*deviceForTest(slot, forceChannel, zones), data, n);
}

std::vector<neost::midi::OpenEndpoint> MidiInHost::openEndpoints() const {
    std::vector<neost::midi::OpenEndpoint> out;
    out.reserve(devices_.size());
    for (const auto& d : devices_) {
#if defined(NEOST_MIDI_WINMM)
        out.push_back({d->name, d->uid, d->configIndex});   // HMIDIIN : rien à comparer à l'énumération
#else
        out.push_back({d->name, d->uid, d->configIndex, d->src});
#endif
    }
    return out;
}

std::vector<std::string> MidiInHost::openNames() const {
    std::vector<std::string> out;
    out.reserve(devices_.size());
    for (const auto& d : devices_) out.push_back(d->name);
    return out;
}

// -----------------------------------------------------------------------------
//  Énumération des sources
// -----------------------------------------------------------------------------
#if defined(__APPLE__) && !defined(NEOST_MIDI_ALSA)
namespace {
// kMIDIPropertyUniqueID : STABLE d'un branchement à l'autre. Seul critère qui sépare
// deux claviers du même modèle, qui portent rigoureusement le même nom.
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

std::vector<neost::midi::Endpoint> MidiInHost::sources() {
    std::vector<neost::midi::Endpoint> out;
#if defined(NEOST_MIDI_ALSA)
    // Une SOURCE se lit et se laisse abonner : READ | SUBS_READ. L'identifiant vient
    // de l'adresse de la carte (cf. MidiAlsa.hpp) — vide pour un client logiciel.
    out = neost::midi::alsa::endpoints(neost::midi::alsa::enumerate(
        SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ));
#elif defined(__APPLE__)
    const ItemCount n = MIDIGetNumberOfSources();
    for (ItemCount i = 0; i < n; ++i) {
        const MIDIEndpointRef e = MIDIGetSource(i);
        std::string nm = displayName(e);
        // « NeoST MIDI OUT » est NOTRE propre source virtuelle : la proposer en entrée
        // offrirait un bouclage OUT→IN déguisé, avec le larsen que la fiche de bouclage
        // débranchée par défaut cherche précisément à éviter.
        if (!nm.empty() && nm.rfind("NeoST", 0) != 0) out.push_back({std::move(nm), uniqueId(e), std::uintptr_t(e)});
    }
#elif defined(NEOST_MIDI_WINMM)
    for (const auto& d : neost::midi::winmm::inputs()) out.push_back(d.ep);
#endif
    return out;
}

// -----------------------------------------------------------------------------
//  Ouverture / fermeture
// -----------------------------------------------------------------------------
#if defined(__APPLE__) && !defined(NEOST_MIDI_ALSA)
// Callback CoreMIDI : thread temps réel du serveur MIDI. srcConnRefCon identifie
// LA SOURCE (posé à la connexion) — c'est ce qui permet à chaque appareil d'avoir
// son propre décodeur, donc à la fusion de se faire aux frontières de messages.
void MidiInHost::coreMidiRead(const ::MIDIPacketList* pkts, void* refCon, void* srcRef) {
    auto* self = static_cast<MidiInHost*>(refCon);
    auto* dev  = static_cast<Device*>(srcRef);
    if (!self || !dev || !pkts) return;
    // srcConnRefCon n'est déréférencé qu'APRÈS vérification d'appartenance, sous
    // devMtx_ (cf. sa déclaration : rien ne garantit qu'un callback en vol soit
    // terminé quand la connexion est coupée). Le verrou reste pris pendant feed :
    // c'est lui qui fait attendre close() jusqu'à la fin du paquet en cours.
    std::lock_guard<std::mutex> lk(self->devMtx_);
    bool ours = false;
    for (const auto& d : self->devices_)
        if (d.get() == dev) { ours = true; break; }
    if (!ours) return;                       // callback tardif : le Device est parti
    const MIDIPacket* p = &pkts->packet[0];
    for (UInt32 i = 0; i < pkts->numPackets; ++i) {
        self->feed(*dev, p->data, p->length);
        p = MIDIPacketNext(p);
    }
}
#endif

std::size_t MidiInHost::setDevices(const std::vector<Want>& want) {
    if (want.empty()) { close(); failed_.clear(); return 0; }

    // Appariement AVANT ouverture : identifiant d'abord, nom ensuite, et jamais deux
    // fois le même point (cf. MidiEndpoint.hpp). Deux claviers du même modèle sont
    // ainsi ouverts chacun sur le sien, au lieu que le premier soit pris deux fois.
    const auto have = sources();
    std::vector<neost::midi::Wanted> keys;
    keys.reserve(want.size());
    for (const Want& w : want) keys.push_back({w.name, w.uid});
    const std::vector<int> pick = neost::midi::matchEndpoints(keys, have);
    const auto open = openEndpoints();
    // Un échec d'ouverture se dit une fois, pas à chaque re-tentative (1 Hz).
    std::vector<std::string> failed;
    const auto firstFailure = [&](const neost::midi::Endpoint& ep) {
        failed.push_back(ep.name + '\n' + ep.uid);
        return std::find(failed_.begin(), failed_.end(), failed.back()) == failed_.end();
    };
    // Ce qui est déjà ouvert et toujours voulu RESTE ouvert (cf. keepOpen) : ni son
    // décodeur, ni le tampon de gigue ne sont perdus. Seul le reste se ferme.
    const auto settle = [&](const std::vector<int>& keep) {
        std::vector<bool> kept(open.size(), false);
        {
            std::lock_guard<std::mutex> lk(devMtx_);
            for (std::size_t w = 0; w < keep.size(); ++w)
                if (keep[w] >= 0) {
                    Device& d = *devices_[std::size_t(keep[w])];
                    kept[std::size_t(keep[w])] = true;
                    d.configIndex = w; d.forceChannel = want[w].forceChannel; d.zones = want[w].zones;
                }
        }
        for (std::size_t o = open.size(); o-- > 0;)
            if (!kept[o]) closeDevice(o);
    };
#if defined(NEOST_MIDI_ALSA)
    (void)firstFailure;
    // Session, port et thread lecteur : un seul pour toute la durée d'ouverture.
    const bool fresh = !seq_;
    snd_seq_t* seq = static_cast<snd_seq_t*>(seq_);
    int port = int(port_) - 1;
    snd_midi_event_t* dec = static_cast<snd_midi_event_t*>(dec_);
    if (fresh) {
        if (snd_seq_open(&seq, "default", SND_SEQ_OPEN_DUPLEX, 0) < 0) {
            std::fprintf(stderr, "[midi-in] ALSA sequencer unavailable\n");
            return 0;
        }
        snd_seq_set_client_name(seq, "NeoST");
        // UN port d'écoute pour toutes les sources : la fusion se fait chez nous, et
        // l'événement ALSA porte son adresse d'origine (ev->source) — de quoi retrouver
        // le décodeur de chaque appareil.
        port = snd_seq_create_simple_port(
            seq, "NeoST MIDI IN",
            SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_WRITE,
            SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
        if (port < 0) { snd_seq_close(seq); return 0; }
        if (snd_midi_event_new(1024, &dec) < 0) {
            snd_seq_delete_simple_port(seq, port); snd_seq_close(seq);
            return 0;
        }
        // no_status(1) : chaque message ressort avec son statut. La compaction du
        // running status se fait ensuite, sur le flux FUSIONNÉ (cf. emitMessage).
        snd_midi_event_no_status(dec, 1);
    }

    // Appariement refait sur CETTE session : l'index rendu désigne directement le
    // client et le port (l'ancienne version retrouvait le port par nom et rang parmi
    // les homonymes, dans une seconde énumération). `pick`, calculé plus haut sur
    // sources(), sert aux autres backends.
    const auto ports = neost::midi::alsa::enumerate(
        seq, SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ);
    const auto eps = neost::midi::alsa::endpoints(ports);
    const std::vector<int> pickA = neost::midi::matchEndpoints(keys, eps);
    const std::vector<int> keep = neost::midi::keepOpen(pickA, eps, open);
    settle(keep);
    for (std::size_t wi = 0; wi < want.size(); ++wi) {
        if (pickA[wi] < 0 || keep[wi] >= 0) continue;   // débranché (l'appelant re-tentera), ou déjà ouvert
        const Want& w = want[wi];
        const auto& pt = ports[std::size_t(pickA[wi])];
        if (snd_seq_connect_from(seq, port, pt.client, pt.port) < 0) continue;
        auto d = std::make_unique<Device>();
        d->owner = this; d->name = pt.ep.name; d->uid = pt.ep.uid;
        d->configIndex = wi;
        d->forceChannel = w.forceChannel; d->zones = w.zones;
        d->src = (uint32_t(pt.client) << 8 | uint32_t(pt.port)) + 1;
        {
            std::lock_guard<std::mutex> lk(devMtx_);   // le thread lecteur peut déjà tourner
            devices_.push_back(std::move(d));
        }
        std::fprintf(stderr, "[midi-in] \"%s\" -> MIDI IN (ALSA %d:%d%s%s)%s%s\n",
                     pt.ep.name.c_str(), pt.client, pt.port,
                     pt.ep.uid.empty() ? "" : ", uid ", pt.ep.uid.c_str(),
                     w.forceChannel ? " channelized" : "", w.zones.empty() ? "" : " zoned");
        // Repli par NOM : l'identifiant ALSA porte la PRISE USB, un changement de
        // prise le fait varier (comme sous Windows).
        if (!w.uid.empty() && !pt.ep.uid.empty() && pt.ep.uid != w.uid)
            std::fprintf(stderr, "[midi-in] note: \"%s\" opened by NAME — its unique id "
                         "differs (configured %s, found %s): other USB port, or "
                         "same-model replacement?\n",
                         pt.ep.name.c_str(), w.uid.c_str(), pt.ep.uid.c_str());
    }
    sortDevices();
    if (fresh) {
        seq_ = seq; dec_ = dec; port_ = uint32_t(port) + 1;
        stop_ = false;
        if (!devices_.empty()) reader_ = std::thread([this] { readerLoop(); });
    }
    if (devices_.empty()) { close(); return 0; }
    return devices_.size();
#elif defined(__APPLE__)
    (void)firstFailure;
    const std::vector<int> keep = neost::midi::keepOpen(pick, have, open);
    settle(keep);
    MIDIClientRef client = client_;
    MIDIPortRef port = port_;
    if (!client_) {
        if (const OSStatus st = MIDIClientCreate(CFSTR("NeoST IN"), nullptr, nullptr, &client); st != noErr) {
            std::fprintf(stderr, "[midi-in] MIDIClientCreate failed (OSStatus %d): no CoreMIDI "
                         "access from this process?\n", int(st));
            return 0;
        }
        if (MIDIInputPortCreate(client, CFSTR("NeoST IN"), &MidiInHost::coreMidiRead, this, &port) != noErr) {
            MIDIClientDispose(client);
            std::fprintf(stderr, "[midi-in] cannot create the CoreMIDI input port\n");
            return 0;
        }
        client_ = client; port_ = port;
    }
    const ItemCount nsrc = MIDIGetNumberOfSources();
    for (std::size_t wi = 0; wi < want.size(); ++wi) {
        if (pick[wi] < 0 || keep[wi] >= 0) continue;   // débranché (l'appelant re-tentera), ou déjà ouvert
        const Want& w = want[wi];
        const auto& ep = have[std::size_t(pick[wi])];
        // Retrouvé par son IDENTIFIANT : c'est le seul lien fiable entre la liste
        // rendue par sources() (qui saute les noms vides et les nôtres) et CoreMIDI.
        MIDIEndpointRef found = 0;
        for (ItemCount i = 0; i < nsrc; ++i) {
            const MIDIEndpointRef e = MIDIGetSource(i);
            if (uniqueId(e) == ep.uid && displayName(e) == ep.name) { found = e; break; }
        }
        if (!found) continue;
        auto d = std::make_unique<Device>();
        d->owner = this; d->name = ep.name; d->uid = ep.uid;
        d->configIndex = wi;
        d->forceChannel = w.forceChannel; d->zones = w.zones; d->src = found;
        Device* dp = d.get();
        // Dans la liste AVANT la connexion : le callback valide l'appartenance
        // sous devMtx_, et un premier paquet peut arriver dès ConnectSource.
        {
            std::lock_guard<std::mutex> lk(devMtx_);
            devices_.push_back(std::move(d));
        }
        // refCon de la CONNEXION = l'appareil : le callback saura de qui vient
        // chaque paquet, donc quel décodeur alimenter.
        if (MIDIPortConnectSource(port, found, dp) != noErr) {
            std::lock_guard<std::mutex> lk(devMtx_);
            devices_.pop_back();
            std::fprintf(stderr, "[midi-in] cannot connect \"%s\"\n", w.name.c_str());
            continue;
        }
        std::fprintf(stderr, "[midi-in] \"%s\" -> MIDI IN (CoreMIDI uid %s)%s%s\n",
                     ep.name.c_str(), ep.uid.c_str(),
                     w.forceChannel ? " channelized" : "", w.zones.empty() ? "" : " zoned");
        // Repli par NOM assumé (un clavier remplacé par le même modèle doit marcher
        // sans toucher la config) — mais plus en silence : l'identifiant dit que ce
        // n'est PAS la machine configurée, l'utilisateur doit pouvoir le lire.
        if (!w.uid.empty() && !ep.uid.empty() && ep.uid != w.uid)
            std::fprintf(stderr, "[midi-in] note: \"%s\" opened by NAME — its unique id "
                         "differs (configured %s, found %s): same-model replacement?\n",
                         ep.name.c_str(), w.uid.c_str(), ep.uid.c_str());
    }
    sortDevices();
    if (devices_.empty()) { close(); return 0; }
    return devices_.size();
#elif defined(NEOST_MIDI_WINMM)
    const std::vector<int> keep = neost::midi::keepOpen(pick, have, open);
    settle(keep);
    // Le thread PORTE la file de messages, et midiInOpen en prend l'identifiant : il
    // doit donc exister, file créée, AVANT la première ouverture. On l'attend.
    stop_.store(false);
    if (!reader_.joinable()) {
        reader_ = std::thread([this] { readerLoop(); });
        std::unique_lock<std::mutex> lk(startMtx_);
        startCv_.wait(lk, [this] { return readerTid_.load() != 0; });
    }
    const auto devs = neost::midi::winmm::inputs();
    for (std::size_t wi = 0; wi < want.size(); ++wi) {
        if (pick[wi] < 0 || keep[wi] >= 0) continue;   // débranché (l'appelant re-tentera), ou déjà ouvert
        const Want& w = want[wi];
        const auto& ep = have[std::size_t(pick[wi])];
        const int idx = neost::midi::winmm::reFind(devs, ep, pick[wi]);
        if (idx < 0) continue;
        HMIDIIN h = nullptr;
        const MMRESULT r = ::midiInOpen(&h, devs[std::size_t(idx)].id,
                                        DWORD_PTR(readerTid_.load()), 0, CALLBACK_THREAD);
        if (r != MMSYSERR_NOERROR || !h) {
            if (firstFailure(ep))
                std::fprintf(stderr, "[midi-in] cannot open \"%s\": %s\n",
                             ep.name.c_str(), neost::midi::winmm::errorText(r));
            continue;
        }
        auto d = std::make_unique<Device>();
        d->owner = this; d->name = ep.name; d->uid = ep.uid;
        d->configIndex = wi;
        d->forceChannel = w.forceChannel; d->zones = w.zones; d->src = reinterpret_cast<uintptr_t>(h);
        // Tampons SysEx armés AVANT le démarrage : un dump de patch envoyé dans la
        // seconde qui suit ne doit pas tomber faute de tampon libre.
        auto* bufs = new InBuffers();
        for (int b = 0; b < kSysExBuffers; ++b) {
            auto ib = std::make_unique<InBuffer>();
            ib->hdr.lpData = ib->data.data();
            ib->hdr.dwBufferLength = DWORD(ib->data.size());
            if (::midiInPrepareHeader(h, &ib->hdr, sizeof(MIDIHDR)) != MMSYSERR_NOERROR) break;
            if (::midiInAddBuffer(h, &ib->hdr, sizeof(MIDIHDR)) != MMSYSERR_NOERROR) {
                ::midiInUnprepareHeader(h, &ib->hdr, sizeof(MIDIHDR));
                break;
            }
            bufs->push_back(std::move(ib));
        }
        d->hdrs = bufs;
        {
            std::lock_guard<std::mutex> lk(devMtx_);
            devices_.push_back(std::move(d));
        }
        std::fprintf(stderr, "[midi-in] \"%s\" -> MIDI IN (winmm #%u%s%s)%s%s\n",
                     ep.name.c_str(), unsigned(devs[std::size_t(idx)].id),
                     ep.uid.empty() ? "" : ", uid ", ep.uid.c_str(),
                     w.forceChannel ? " channelized" : "", w.zones.empty() ? "" : " zoned");
        // Repli par NOM : sous Windows l'identifiant porte le CHEMIN USB, donc un
        // simple changement de prise le fait varier — d'où le « ? » du message.
        if (!w.uid.empty() && !ep.uid.empty() && ep.uid != w.uid)
            std::fprintf(stderr, "[midi-in] note: \"%s\" opened by NAME — its unique id "
                         "differs (configured %s, found %s): other USB port, or "
                         "same-model replacement?\n",
                         ep.name.c_str(), w.uid.c_str(), ep.uid.c_str());
    }
    sortDevices();
    failed_ = std::move(failed);
    if (devices_.empty()) { close(); return 0; }
    // Démarrage EN DERNIER : aucun MM_MIM_DATA ne peut donc arriver avant que la
    // liste des appareils soit complète, et le thread ne cherchera jamais un
    // appareil qui n'y est pas encore. Sans effet sur un appareil déjà démarré.
    for (const auto& d : devices_) ::midiInStart(reinterpret_cast<HMIDIIN>(d->src));
    return devices_.size();
#else
    (void)pick; (void)open; (void)settle; (void)firstFailure;
    return 0;
#endif
}

// Ordre des lignes de configuration : needsReconnect compare ligne à ligne.
void MidiInHost::sortDevices() {
    std::lock_guard<std::mutex> lk(devMtx_);
    std::sort(devices_.begin(), devices_.end(),
              [](const auto& a, const auto& b) { return a->configIndex < b->configIndex; });
}

// Ferme UN appareil, les autres restant ouverts. La connexion est coupée d'abord ; le
// Device est ensuite retiré sous devMtx_, donc après tout paquet en cours de livraison.
void MidiInHost::closeDevice(std::size_t index) {
#if defined(NEOST_MIDI_ALSA)
    if (seq_ && port_ && devices_[index]->src)
        snd_seq_disconnect_from(static_cast<snd_seq_t*>(seq_), int(port_) - 1,
                                int((devices_[index]->src - 1) >> 8), int((devices_[index]->src - 1) & 0xFF));
#elif defined(__APPLE__)
    if (port_ && devices_[index]->src) MIDIPortDisconnectSource(port_, MIDIEndpointRef(devices_[index]->src));
#endif
    std::lock_guard<std::mutex> lk(devMtx_);
#if defined(NEOST_MIDI_WINMM)
    closeWinmm_(*devices_[index]);
#endif
    devices_.erase(devices_.begin() + std::ptrdiff_t(index));
}

#if defined(NEOST_MIDI_WINMM)
void MidiInHost::closeWinmm_(Device& d) {      // (devMtx_ DÉJÀ pris)
    HMIDIIN h = reinterpret_cast<HMIDIIN>(d.src);
    d.closing = true;           // interdit le ré-armement des tampons rendus
    if (h) {
        ::midiInStop(h);
        ::midiInReset(h);       // rend TOUS les tampons, marqués MHDR_DONE
    }
    if (d.hdrs) {
        auto* bufs = static_cast<InBuffers*>(d.hdrs);
        for (auto& b : *bufs)
            if (h) ::midiInUnprepareHeader(h, &b->hdr, sizeof(MIDIHDR));
        delete bufs;
        d.hdrs = nullptr;
    }
    if (h) ::midiInClose(h);
    // Le thread ne retrouvera plus cet appareil : les MM_MIM_LONGDATA que
    // midiInReset vient de poster tomberont dans le vide, ce qui est
    // exactement ce qu'on veut (leurs tampons n'existent plus).
    d.src = 0;
}
#endif

void MidiInHost::closeBackend() {
#if defined(NEOST_MIDI_ALSA)
    if (reader_.joinable()) { stop_ = true; reader_.join(); }
    if (seq_) {
        snd_seq_t* seq = static_cast<snd_seq_t*>(seq_);
        for (const auto& d : devices_)
            if (port_ && d->src)
                snd_seq_disconnect_from(seq, int(port_) - 1,
                                        int((d->src - 1) >> 8), int((d->src - 1) & 0xFF));
        if (port_) snd_seq_delete_simple_port(seq, int(port_) - 1);
        snd_seq_close(seq); seq_ = nullptr;
    }
    if (dec_) { snd_midi_event_free(static_cast<snd_midi_event_t*>(dec_)); dec_ = nullptr; }
#elif defined(__APPLE__)
    if (port_) {
        for (const auto& d : devices_)
            if (d->src) MIDIPortDisconnectSource(port_, d->src);
        MIDIPortDispose(port_);
    }
    if (client_) MIDIClientDispose(client_);
#elif defined(NEOST_MIDI_WINMM)
    {
        // Sous devMtx_ : le thread lecteur peut être EN TRAIN de lire le tampon d'un
        // MIDIHDR (feed) ; le libérer sous ses pieds serait un usage après libération.
        // Le verrou est relâché AVANT la jonction — un thread qui l'attend doit
        // pouvoir l'obtenir pour atteindre son GetMessage suivant, sans quoi le join
        // ci-dessous ne rendrait jamais la main.
        std::lock_guard<std::mutex> lk(devMtx_);
        stop_.store(true);          // interdit le ré-armement des tampons rendus
        for (const auto& d : devices_) closeWinmm_(*d);
    }
    if (const uint32_t tid = readerTid_.load()) ::PostThreadMessageW(tid, WM_QUIT, 0, 0);
    if (reader_.joinable()) reader_.join();
    readerTid_.store(0);
#endif
    client_ = port_ = 0;
}

void MidiInHost::close() {
    closeBackend();
    {
        // Sous le verrou du callback : un paquet en cours de livraison finit
        // d'être décodé AVANT que ses Device ne soient libérés.
        std::lock_guard<std::mutex> lk(devMtx_);
        devices_.clear();
    }
    std::lock_guard<std::mutex> lk(mtx_);
    jitter_.clear();     // un appareil débranché ne doit pas rejouer son passé
    lastStatus_ = 0;
    pending_.store(0, std::memory_order_relaxed);
}

// -----------------------------------------------------------------------------
//  Boucle de lecture ALSA (CoreMIDI n'en a pas besoin : il appelle notre callback)
// -----------------------------------------------------------------------------
void MidiInHost::readerLoop() {
#if defined(NEOST_MIDI_ALSA)
    snd_seq_t* seq = static_cast<snd_seq_t*>(seq_);
    auto* dec = static_cast<snd_midi_event_t*>(dec_);
    const int nfds = snd_seq_poll_descriptors_count(seq, POLLIN);
    std::vector<pollfd> pfds(nfds > 0 ? std::size_t(nfds) : 1);
    while (!stop_) {
        snd_seq_poll_descriptors(seq, pfds.data(), unsigned(pfds.size()), POLLIN);
        // Timeout de 100 ms : c'est ce qui rend `stop_` efficace — un
        // snd_seq_event_input bloquant ne s'interrompt pas proprement.
        if (::poll(pfds.data(), nfds_t(pfds.size()), 100) <= 0) continue;
        snd_seq_event_t* ev = nullptr;
        while (!stop_ && snd_seq_event_input(seq, &ev) >= 0 && ev) {
            // Retrouve l'appareil par l'adresse d'origine de l'événement : chaque
            // source a son décodeur, sans quoi la fusion mélangerait des octets.
            const uint32_t key = (uint32_t(ev->source.client) << 8 | ev->source.port) + 1;
            // Sous devMtx_ : un appareil peut être ajouté ou fermé pendant que ce thread
            // tourne (setDevices garde ouvert ce qui l'est déjà).
            std::lock_guard<std::mutex> lk(devMtx_);
            Device* dev = nullptr;
            for (const auto& d : devices_) if (d->src == key) { dev = d.get(); break; }
            if (dev) {
                if (ev->type == SND_SEQ_EVENT_SYSEX) {
                    // SysEx livré tel quel : snd_midi_event_decode rend -ENOMEM dès que
                    // le bloc dépasse le tampon, et un dump envoyé d'un seul tenant par
                    // un client en espace utilisateur (aplaymidi, DAW) disparaissait.
                    if (ev->data.ext.ptr && ev->data.ext.len)
                        feed(*dev, static_cast<const uint8_t*>(ev->data.ext.ptr),
                             std::size_t(ev->data.ext.len));
                } else {
                    uint8_t buf[256];
                    const long n = snd_midi_event_decode(dec, buf, sizeof buf, ev);
                    if (n > 0) feed(*dev, buf, std::size_t(n));
                }
            }
            if (snd_seq_event_input_pending(seq, 0) <= 0) break;
        }
    }
#elif defined(NEOST_MIDI_WINMM)
    MSG msg;
    // Force la création de la file AVANT de publier l'identifiant du thread : winmm
    // POSTE ses messages (CALLBACK_THREAD), et poster vers un thread sans file échoue
    // — silencieusement, ce qui donnerait un appareil ouvert mais définitivement muet.
    ::PeekMessageW(&msg, nullptr, WM_USER, WM_USER, PM_NOREMOVE);
    {
        std::lock_guard<std::mutex> lk(startMtx_);
        readerTid_.store(::GetCurrentThreadId());
    }
    startCv_.notify_all();

    while (!stop_.load()) {
        const BOOL got = ::GetMessageW(&msg, nullptr, 0, 0);
        if (got <= 0) break;                       // WM_QUIT (0) ou erreur (-1)
        if (msg.message != MM_MIM_DATA && msg.message != MM_MIM_LONGDATA) continue;
        // wParam = le HMIDIIN de l'appareil : c'est lui qui dit de QUI vient le
        // message, donc quel décodeur alimenter (la fusion se fait aux frontières
        // de messages, cf. l'en-tête).
        std::lock_guard<std::mutex> lk(devMtx_);
        Device* dev = nullptr;
        for (const auto& d : devices_)
            if (d->src && d->src == uintptr_t(msg.wParam)) { dev = d.get(); break; }
        if (!dev) continue;                        // appareil déjà fermé
        if (msg.message == MM_MIM_DATA) {
            // UN message court EMPAQUETÉ dans un mot. Sa longueur se déduit du
            // statut : pousser les trois octets aveuglément ajouterait une donnée
            // fantôme après un Program Change (cf. shortMessageLength).
            const DWORD packed = DWORD(msg.lParam);
            const uint8_t b[3] = {uint8_t(packed), uint8_t(packed >> 8), uint8_t(packed >> 16)};
            const int len = neost::midi::shortMessageLength(b[0]);
            if (len > 0) feed(*dev, b, std::size_t(len));
        } else {
            auto* hdr = reinterpret_cast<MIDIHDR*>(msg.lParam);
            if (!hdr) continue;
            // Le tampon doit être À CET appareil : un message posté par un appareil fermé
            // depuis désigne un en-tête libéré, et winmm peut rendre le même handle.
            bool mine = false;
            if (dev->hdrs)
                for (const auto& b : *static_cast<InBuffers*>(dev->hdrs)) mine = mine || &b->hdr == hdr;
            if (!mine) continue;
            if (hdr->dwBytesRecorded > 0)
                feed(*dev, reinterpret_cast<const uint8_t*>(hdr->lpData),
                     std::size_t(hdr->dwBytesRecorded));
            // Ré-armement : LÉGAL ICI (thread ordinaire), interdit dans un callback
            // winmm — c'est toute la raison du CALLBACK_THREAD. Jamais pendant la
            // fermeture : midiInReset rend les tampons pour qu'on les libère, les
            // remettre en file les reprendrait au pilote.
            if (!stop_.load() && !dev->closing)
                ::midiInAddBuffer(reinterpret_cast<HMIDIIN>(dev->src), hdr, sizeof(MIDIHDR));
        }
    }
#endif
}
