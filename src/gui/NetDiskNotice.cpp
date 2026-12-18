// =============================================================================
//  NetDiskNotice.cpp — cf. NetDiskNotice.hpp.
//
//  Le catalogue n'est relu que quand l'image montée en A: change (chemin), par les
//  secteurs logiques du FDC (Fdc::readLogicalSector, sans effet sur la machine) : toutes
//  les façons d'insérer une disquette (bibliothèque, glisser-déposer, menu, ligne de
//  commande, reprise d'état) passent donc par ici sans crochet de plus.
// =============================================================================
#include "gui/NetDiskNotice.hpp"

#include <cstdio>
#include <set>

#include "imgui.h"
#include "core/Machine.hpp"
#include "gui/App.hpp"
#include "gui/ConfigWindow.hpp"
#include "gui/Theme.hpp"
#include "io/FloppyCatalog.hpp"
#include "util/Log.hpp"

namespace {
struct NoticeState {
    std::string path;                 // image montée en A: au dernier relevé
    std::string driver;               // pilote trouvé sur cette image, vide sinon
    std::set<std::string> declined;   // images pour lesquelles l'utilisateur a dit non
    bool asked = false;               // bouton pressé : la carte arrive avec le redémarrage
    bool card = false;                // NE2000 branchée (EtherNEC ou NetUSBee) au dernier relevé
    neost::NetCardAdvice advice = neost::NetCardAdvice::None;
};
NoticeState N;
}  // namespace

void drawNetDiskNotice(App& A, Machine& machine, ConfigUi& cfgUi) {
    const std::string& mounted = machine.fdc.mountedPath(0);
    if (mounted != N.path) {
        N.path = mounted;
        N.driver.clear();
        N.asked = false;
        if (!mounted.empty()) {
            neost::FloppyCatalog cat;
            const Fdc& fdc = machine.fdc;
            if (neost::readFloppyCatalog([&fdc](int lsn, uint8_t* out) { return fdc.readLogicalSector(0, lsn, out); }, cat))
                N.driver = neost::etherNecDriverOnFloppy(cat);
            if (!N.driver.empty() && neost::log::verbose())
                std::fprintf(stderr, "[netdisk] network card driver %s on the floppy in A:\n", N.driver.c_str());
        }
    }
    N.card = machine.ne2000.enabled();
    const bool portTaken = !machine.bus.cart.empty() || machine.dongle.attached();
    N.advice = neost::netCardAdvice(!N.driver.empty(), machine.ne2000.enabled() || N.asked,
                                    N.declined.count(N.path) != 0, portTaken);
    if (N.advice == neost::NetCardAdvice::None || A.kiosk) return;

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + vp->WorkSize.x * 0.5f, vp->WorkPos.y + vp->WorkSize.y - 40.0f),
                            ImGuiCond_Appearing, ImVec2(0.5f, 1.0f));
    ImGui::SetNextWindowSize(ImVec2(ImGui::GetFontSize() * 26.0f, 0.0f), ImGuiCond_Appearing);
    if (!ImGui::Begin("This disk needs the network card", nullptr,
                      ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking)) {
        ImGui::End();
        return;
    }
    ImGui::TextWrapped("The floppy in drive A carries %s, the driver of the EtherNEC network card. "
                       "Without the card, it waits for the network and then fails.", N.driver.c_str());
    if (N.advice == neost::NetCardAdvice::PortTaken) {
        ImGui::PushStyleColor(ImGuiCol_Text, theme::palette().warn);
        ImGui::TextWrapped("The EtherNEC plugs into the cartridge port, which is taken (%s). "
                           "Remove it first, then turn on the card in Configuration > Network.",
                           machine.dongle.attached() ? "a Steinberg key" : "a cartridge");
        ImGui::PopStyleColor();
        if (ImGui::Button("OK")) {
            N.declined.insert(N.path);
            if (neost::log::verbose()) std::fprintf(stderr, "[netdisk] port taken, noted\n");
        }
    } else {
        if (ImGui::Button("Plug in the network card and restart")) {
            // Mêmes requêtes que la page Network : l'EtherNEC (redémarrage quand elle change)
            // puis le NAT, qui la relie à Internet par l'hôte ; neost.cfg les retient.
            cfgUi.reqEther = 1;
            cfgUi.reqNat = 1;
            N.asked = true;
            if (neost::log::verbose()) std::fprintf(stderr, "[netdisk] EtherNEC and NAT requested\n");
        }
        theme::tooltip("Turns on the EtherNEC card and NAT networking, then restarts the Atari");
        ImGui::SameLine();
        if (ImGui::Button("Not now")) {
            N.declined.insert(N.path);
            if (neost::log::verbose()) std::fprintf(stderr, "[netdisk] declined for this disk\n");
        }
        theme::tooltip("Not asked again for this disk until NeoST quits");
    }
    ImGui::End();
}

void netDiskLogState(const std::string& tag) {
    const char* advice = N.advice == neost::NetCardAdvice::Offer       ? "offer"
                       : N.advice == neost::NetCardAdvice::PortTaken ? "port-taken"
                                                                     : "none";
    std::fprintf(stderr, "[netdisk] state %s: driver=%s advice=%s declined=%zu asked=%d card=%d\n", tag.c_str(),
                 N.driver.empty() ? "-" : N.driver.c_str(), advice, N.declined.size(), N.asked ? 1 : 0, N.card ? 1 : 0);
}
