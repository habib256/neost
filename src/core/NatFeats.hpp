#pragma once
#include "NfArgs.hpp"
#include "NfVdi.hpp"
#include "net/NetBackend.hpp"
#include <memory>
#include <string>

class StateArchive;
class Bus;
class Cpu68k;
class NfHostFs;
class NfVdi;

class NatFeats {
public:
    NatFeats(Bus&, Cpu68k&);
    ~NatFeats();
    NatFeats(const NatFeats&) = delete;
    NatFeats& operator=(const NatFeats&) = delete;
    void reset();
    void poll();
    bool hasVdi() const { return bool(vdi); }
    // Activité du pilote fVDI (observation de l'hôte, cf. NfVdiActivity) ; nulle sans fVDI.
    NfVdiActivity vdiActivity() const;
    void serializeDisplay(StateArchive& ar);
    void afterLoad();
    bool irq() const { return !packet.empty(); }
    int32_t invoke(bool lookup, uint32_t sp, bool supervisor, uint32_t cycles);
    bool configure(bool basic, bool graphics, const std::string& folder,
                   bool writable, std::unique_ptr<NetBackend> backend);
    void enableVdi();
    const uint32_t* display(int& width, int& height);
    std::unique_ptr<NetBackend> network;
    std::function<std::string()> getText;
    std::function<void(const std::string&)> putText;
    std::function<void(bool)> speed;
    bool enabled = false, debugger = false, fast = false;
    bool exiting = false;
    int exitCode = 0, reboot = 0;
private:
    Bus& bus;
    Cpu68k& cpu;
    std::unique_ptr<NfHostFs> fs;
    std::unique_ptr<NfVdi> vdi;
    std::vector<uint32_t> novaPixels;
    bool started = false;
    // Convention des pointeurs du noyau, apprise à la recherche d'un nom (cf. dispatch).
    // Non sérialisée : un état relu ailleurs reprend « physique », celle d'un noyau démarré.
    bool physicalPointers = true;
    std::vector<uint8_t> packet;
    enum class Clip { Closed, Read, Write };
    Clip clip = Clip::Closed;
    std::string buffer;
    std::string stderrLine;                       // ligne en cours de NF_STDERR (cf. expectedNote)
    static const char* expectedNote(const std::string& text);
    int32_t clipboard(unsigned, NfArgs&);
    int32_t ethernet(unsigned, NfArgs&);
    bool transfer(uint32_t addr, void* data, size_t size, bool write, bool super, bool physical);
    int32_t dispatch(bool, bool, uint32_t, NfArgs&);
};
