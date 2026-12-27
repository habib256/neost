#pragma once
#include "core/Machine.hpp"
#include "net/NatBackend.hpp"
#include <cstdio>

// Options de session uniquement. Un état invité ne peut jamais autoriser
// un accès supplémentaire aux fichiers, au réseau ou au presse-papiers.
struct Workstation {
    bool natfeats = false, vdi = false, nova = false, clipboard = false, ethernet = false;
    bool hostfsWrite = false;
    std::string hostfs;

    bool configure(Machine& m, const NatBackend::Options& options) const {
        if (nova && (vdi || (m.machineType() != MachineType::Tt && m.machineType() != MachineType::MegaSte))) {
            std::fprintf(stderr, "--nova requires TT or Mega STE and excludes --fvdi\n");
            return false;
        }
        if (hostfsWrite && hostfs.empty()) {
            std::fprintf(stderr, "--hostfs-write requires --hostfs DIR\n");
            return false;
        }
        std::unique_ptr<NetBackend> backend;
        if (ethernet) {
            // Un port publié par l'ancien NAT serait occupé pour le nouveau.
            if (!options.forwards.empty()) m.nf.network.reset();
            auto nat = std::make_unique<NatBackend>();
            if (!nat->open(options)) {
                std::fprintf(stderr, "--nf-ethernet: %s\n", nat->lastError().c_str());
                return false;
            }
            backend = std::move(nat);
        }
        if (!m.nf.configure(natfeats || clipboard, vdi, hostfs, hostfsWrite, std::move(backend))) {
            std::fprintf(stderr, "--hostfs: cannot mount %s on P: (%s)\n", hostfs.c_str(),
                         hostfsWrite ? "read/write" : "read-only");
            return false;
        }
        m.bus.setNovaEnabled(nova);
        return true;
    }
};
