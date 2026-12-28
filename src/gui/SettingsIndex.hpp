// =============================================================================
//  SettingsIndex — où est ce réglage ? Table lue par la recherche de Configuration et par la palette de commandes.
//
//  `label` : le libellé à l'écran, tel quel (tools/run_gui_windows.py vérifie qu'il existe encore dans le code).
//  `words` : ce que quelqu'un taperait sans connaître ce libellé.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#pragma once
#include <algorithm>
#include <cctype>
#include <string>

#include "gui/ConfigWindow.hpp"

struct SettingEntry { int page; const char* label; const char* words; };

inline constexpr SettingEntry kSettings[] = {
    {kCfgMachine, "Machine model", "computer st ste mega falcon tt atari"},
    {kCfgMachine, "FPU socket", "coprocessor 68881 68882 math floating point"},
    {kCfgMachine, "Master quartz", "clock speed mhz frequency crystal pal ntsc"},
    {kCfgMachine, "Video wake state", "wakestate ws1 ws2 ws3 ws4 mmu glue overscan sync st"},
    {kCfgMem, "ST-RAM", "memory size megabytes ram"},
    {kCfgMem, "TT-RAM", "fast ram memory alt"},
    {kCfgMem, "Floppy drive", "high density tt 1.44 720"},
    {kCfgRom, "TOS images", "rom emutos system version country language"},
    {kCfgHd, "Hard disks", "acsi scsi ide gemdos folder drive c image partition cd-rom"},
    {kCfgCart, "Cartridge", "rom port plug diagnostic"},
    {kCfgNet, "Network", "ethernet internet ethernec netusbee modem usb bbs"},
    {kCfgDongle, "CARTRIDGE PORT KEY", "steinberg cubase notator dongle protection c-lab"},
    {kCfgDongle, "ONE DEVICE PER PORT", "covox dac printer freezer ripper adapter parallel serial"},
    {kCfgScreen, "Atari monitor", "colour color monochrome mono vga rgb tv sm124"},
    {kCfgScreen, "Boot resolution", "falcon mode 640x480 overscan"},
    {kCfgScreen, "Auto zoom (adaptive framing)", "borders overscan crop fit size"},
    {kCfgScreen, "Picture shape", "aspect ratio 4:3 16:9 pal ntsc square pixels stretch width height"},
    {kCfgScreen, "CRT look", "scanlines monitor effect shader curvature mask tv"},
    {kCfgSound, "Master volume", "loud mute sound audio"},
    {kCfgSound, "Floppy drive sound", "noise motor click head"},
    {kCfgSound, "Mixer", "balance gain ym dma level channel"},
    {kCfgMidi, "Built-in General MIDI synth", "gm soundfont music instrument"},
    {kCfgMidi, "Roland MT-32 / CM-32L", "munt synth music sierra"},
    {kCfgMidi, "Output lead (ms)", "latency delay timing"},
    {kCfgMidi, "MIDI Time Code out", "mtc sync daw"},
    {kCfgMidi, "Loopback cable OUT->IN", "thru cable test"},
    {kCfgMidi, "MIDI RING OVER UDP", "midi maze network game multiplayer online"},
    {kCfgMidi, "Panic - all notes off", "stuck note silence"},
    {kCfgInput, "Port 0 (mouse port)", "joystick gamepad controller two players"},
    {kCfgInput, "Port 1 (joystick port)", "gamepad controller pad"},
    {kCfgInput, "Keyboard joystick emulation active", "arrows f11 cursor"},
    {kCfgInput, "Analog stick dead zone", "drift sensitivity pad"},
    {kCfgInput, "A click on the screen captures the mouse", "grab release lock pointer"},
    {kCfgInput, "Desktop mouse (GEM, no capture)", "pointer cursor seamless"},
    {kCfgInput, "Emulated mouse speed", "sensitivity slow fast dpi pointer"},
    {kCfgInput, "STE joypad ports follow the ST joysticks", "jagpad enhanced db15"},
    {kCfgEmul, "Real keyboard processor (HD6301)", "ikbd rom lle froggies"},
    {kCfgEmul, "Floppy access speed", "fast fdc turbo loading accelerate"},
    {kCfgEmul, "Machine state (save-state)", "snapshot quick save load"},
    {kCfgEmul, "Rewind (Ctrl+Alt+R)", "back in time undo history"},
    {kCfgWorkstation, "Fast boot to the desktop", "workstation freemint start quick turbo boot"},
    {kCfgWorkstation, "NatFeats", "native logging debugger aranym workstation"},
    {kCfgWorkstation, "fVDI virtual display", "aranym high resolution graphics screen"},
    {kCfgWorkstation, "NOVA ET4000", "graphics vme tt mega ste"},
    {kCfgWorkstation, "Share text clipboard", "copy paste interchange host guest"},
    {kCfgWorkstation, "NatFeat Ethernet", "network nat nfeth internet"},
    {kCfgWorkstation, "Mount HostFS at P:", "shared directory mint folder hostfs storage"},
    {kCfgWorkstation, "Allow HostFS writes", "hostfs read only write permission"},
    {kCfgInterface, "Accent", "theme colour color blue green amber red look"},
    {kCfgInterface, "Size of texts and buttons", "zoom font bigger smaller scale dpi"},
    {kCfgInterface, "Layout", "windows docking play music debug arrange"},
    {kCfgProfiles, "Save current settings", "profile preset configuration backup"},
    {kCfgKiosk, "Kiosk", "arcade cabinet full screen frozen"},
};

// Chaque mot tapé commence un mot du libellé ou des mots associés : « rom » ne trouve pas « monochrome ».
inline bool settingMatches(const SettingEntry& s, const char* query) {
    auto lower = [](std::string t) { for (char& c : t) c = char(std::tolower(static_cast<unsigned char>(c))); return t; };
    const std::string hay = lower(std::string(s.label) + " " + s.words);
    std::string q = lower(query);
    for (std::size_t at = 0; at < q.size();) {
        const std::size_t end = std::min(q.find(' ', at), q.size());
        if (end > at) {
            const std::string word = q.substr(at, end - at);
            bool found = false;
            for (std::size_t i = hay.find(word); i != std::string::npos && !found; i = hay.find(word, i + 1))
                found = i == 0 || !std::isalnum(static_cast<unsigned char>(hay[i - 1]));
            if (!found) return false;
        }
        at = end + 1;
    }
    return true;
}
