// Import et export du Paint editor. La conversion travaille sur une copie immuable
// hors du fil de rendu. Aucun accès à la machine depuis le fil de conversion.
#include "gui/PaintFiles.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <future>
#include <memory>
#include <utility>
#include "imgui.h"
#include "core/Machine.hpp"
#include "gui/App.hpp"
#include "gui/FileDialog.hpp"
#include "gui/Panels.hpp"
#include "gui/StateSlots.hpp"
#include "gui/Theme.hpp"
#include "gui/StScreenView.hpp"
#include "util/HostFile.hpp"
#include "util/Log.hpp"
#include "util/Png.hpp"
#include "util/SpectrumDisk.hpp"
#include "util/Utf8Io.hpp"

namespace {
using namespace neost::paint;
namespace sp = neost::spectrum512;
namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;
constexpr const char* formats = "png,jpg,jpeg,bmp,pi1,pi2,pi3,neo,spu,spc";
constexpr const char* modal = "Import picture###paint-import";
struct Options {
    int planes = 4, dither = 85;
    bool optimize = true;
    bool spc = false, spectrum = false, ste = false, crop = true;
    float zoom = 1, x = 0, y = 0;
};
struct View {
    Indexed indexed;
    sp::Picture picture{};
    Image image;
    std::vector<uint32_t> argb;
    void decode() {
        image.width = sp::kWidth;
        image.height = sp::kHeight;
        image.rgb.resize(sp::kWidth * sp::kHeight * 3);
        // Même échelle que le Shifter du bureau (34 par marche ST, 17 sur STE).
        // Le décodeur générique étend, lui, le blanc maximal ST à 255.
        if (picture.bitmap[0]==0x3542 && picture.bitmap[1]==0x4954) {
            sp::render(picture,sp::formatTable(),image.rgb.data());
            return;
        }
        auto* pixel=image.rgb.data();
        for (int y=0;y<sp::kHeight;++y) for (int x=0;x<sp::kWidth;++x) {
            const int c=sp::pixelIndex(picture,x,y);
            const auto argb=Shifter::stColorToArgb(picture.palette[y*48+sp::formatSlot(x,c)]);
            for (int shift : {16,8,0}) *pixel++=uint8_t(argb>>shift);
        }
    }
    void pixels() {
        argb.resize(image.rgb.size()/3);
        for (size_t i = 0; i < argb.size(); ++i) {
            const auto* p = &image.rgb[3*i];
            argb[i] = 0xff000000u | (uint32_t(p[0])<<16) | (uint32_t(p[1])<<8) | p[2];
        }
    }
};
struct Files {
    bool choose = false, open = false, dirty = false, upload = false;
    std::string path, error, status, boot;
    std::shared_ptr<const Image> source;
    Options opt;
    View view;
    GlScreen texture;
    std::future<View> worker;
    // Un nouveau réglage invalide aussi un calcul déjà lancé.
    unsigned generation = 0, running = 0;
    int pen = -1, lastX = -1, lastY = -1;
    std::vector<sp::Picture> history;
    void invalidate() {
        ++generation;
        dirty = true;
        pen = lastX = -1;
        history.clear();
        status.clear();
    }
} files;

bool enhanced(const Machine& m) {
    return m.machineType() == MachineType::Ste || m.machineType() == MachineType::MegaSte;
}
std::string extension(const std::string& path) {
    auto ext = neost::u8::path(path).extension().string();
    for (char& c : ext) if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    return ext;
}
View convertImage(std::shared_ptr<const Image> source, Options o) {
    View result;
    if (o.spectrum) {
        auto resized = resizeImage(*source, 320, 199, o.crop, o.zoom, o.x, o.y);
        sp::Options settings;
        settings.ste = o.ste;
        settings.dither = o.dither;
        settings.optimize = o.optimize;
        if (o.optimize) settings.keep = 0;
        auto table = sp::formatTable();
        if (o.spc) for (auto& slots : table.slot) slots[15]=-1;
        result.picture = sp::convert(resized.rgb.data(), table, settings);
        result.decode();
    } else {
        const auto resized = resizeImage(*source, o.planes==4 ? 320 : 640, o.planes==1 ? 400 : 200,
                                         o.crop, o.zoom, o.x, o.y);
        result.indexed = quantize(resized, o.planes, o.ste, o.dither);
        result.image = renderIndexed(result.indexed);
    }
    result.pixels();
    return result;
}
void load(App& app, const Surface& target) {
    auto& f = files;
    f.open = false;
    f.invalidate();
    f.dirty = f.upload = false;
    f.source.reset();
    f.view = View{};
    f.error.clear();
    f.opt = Options{};
    f.opt.planes = target.planes;
    f.opt.ste = enhanced(*app.machine);
    std::ifstream in(neost::u8::path(f.path),std::ios::binary|std::ios::ate);
    const auto length = in.tellg();
    if (length <= 0 || length > 64*1024*1024) {
        f.error = "Cannot read this file (limit 64 MiB).";
        return;
    }
    Bytes data(static_cast<size_t>(length));
    if (!in.seekg(0).read(reinterpret_cast<char*>(data.data()),length)) {
        f.error = "Incomplete file.";
        return;
    }
    const auto ext = extension(f.path);
    auto src = std::make_shared<Image>();
    if (ext==".spu" || ext==".spc") {
        auto decode = ext==".spu" ? sp::decodeSpu : sp::decodeSpc;
        if (!decode(data.data(),data.size(),f.view.picture)) {
            f.error = "Invalid Spectrum 512 picture.";
            return;
        }
        f.opt.spectrum = true;
        f.opt.ste = sp::isSte(f.view.picture);
        f.view.decode();
        *src = f.view.image;
    } else if (ext==".neo" || ext==".pi1" || ext==".pi2" || ext==".pi3") {
        if (!decodeAtari(data,f.view.indexed)) {
            f.error = "Invalid Degas or NEOchrome picture.";
            return;
        }
        f.opt.planes = f.view.indexed.planes;
        const auto& pal = f.view.indexed.palette;
        f.opt.ste = std::any_of(pal.begin(),pal.end(),[](uint16_t c){return (c&0x888)!=0;});
        f.view.image = renderIndexed(f.view.indexed);
        *src = f.view.image;
    } else {
        if (!loadImage(data,*src,f.error)) return;
        f.dirty = true;
    }
    f.source = std::move(src);
    if (!f.dirty) { f.view.pixels(); f.upload = true; }
}
void pollConversion() {
    auto& f = files;
    if (f.worker.valid() && f.worker.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
        auto result = f.worker.get();
        if (f.running==f.generation) {
            f.view = std::move(result);
            f.upload = true;
        }
    }
    if (f.dirty && !f.worker.valid() && !ImGui::IsAnyItemActive()) {
        f.running = f.generation;
        f.worker = std::async(std::launch::async,convertImage,f.source,f.opt);
        f.dirty = false;
    }
    if (f.upload) {
        if (!f.texture.tex) f.texture.init();
        f.texture.update(f.view.argb.data(),f.view.image.width,f.view.image.height);
        f.upload = false;
        if (neost::log::verbose()) std::fprintf(stderr,"[paint] preview %dx%d %s\n",f.view.image.width,
            f.view.image.height,f.opt.spectrum ? "Spectrum" : "indexed");
    }
}

// Les exports vont dans pictures/ avec un nom disponible, même en cas de double clic.
std::string save(App& app, const std::string& ext, const Bytes& data) {
    auto& status = files.status;
    if (data.empty()) { status = "This picture cannot be encoded in that format."; return {}; }
    std::error_code ec;
    const auto base = userFileBase(app,"pictures")+"-paint";
    for (int i=1;i<=999;++i) {
        const auto name = base+(i==1 ? "" : "-"+std::to_string(i))+ext;
        if (fs::exists(neost::u8::path(name),ec)) continue;
        if (ec) { status = ec.message(); return {}; }
        if (!neost::hostfile::replaceContents(name,data.data(),data.size(),status)) return {};
        status = "Saved "+name;
        if (neost::log::verbose()) std::fprintf(stderr,"[paint] %s\n",status.c_str());
        return name;
    }
    status = "No free file name.";
    return {};
}
void saveIndexed(App& app, const Indexed& image, bool neo) {
    save(app,neo ? ".NEO" : image.planes==4 ? ".PI1" : image.planes==2 ? ".PI2" : ".PI3",
         encodeAtari(image,neo));
}
bool validTarget(const Surface& s) {
    return (s.planes==4 || s.planes==2 || s.planes==1) &&
           s.width >= (s.planes==4 ? 320 : 640) && s.height == (s.planes==1 ? 400 : 200);
}
void exportRam(App& app, const Surface& s, bool neo) {
    auto& m = *app.machine;
    Indexed indexed;
    indexed.planes = s.planes;
    for (unsigned i=0;i<16;++i) indexed.palette[i] = m.bus.stPaletteWord(i);
    BusMemory mem(m.bus,&m.cpu);
    Stroke none;
    Canvas canvas(mem,s,none);
    for (int y=0;y<s.height;++y) for (int x=0;x<(s.planes==4?320:640);++x) {
        const int c = canvas.pixel(x,y);
        if (c<0) {files.status = "The picture extends outside memory."; return;}
        indexed.pixels.push_back(uint8_t(c));
    }
    saveIndexed(app,indexed,neo);
}

// Retouche Spectrum : le crayon choisit, parmi les seize registres accessibles
// au pixel, celui dont la couleur est la plus proche de la teinte prélevée.
void spectrumPen(int x,int y,bool start,bool pick) {
    auto& f = files;
    auto& pic = f.view.picture;
    if (pick) {
        f.pen = int(f.view.argb[size_t(y*320+x)] & 0xFFFFFFu);
        return;
    }
    if (f.pen<0) return;
    if (start) {
        if (f.history.size()==32) f.history.erase(f.history.begin());
        f.history.push_back(pic);
        f.lastX = x;
        f.lastY = y;
    }
    if (f.lastX<0) return;
    for (Point pt : linePoints(f.lastX,f.lastY,x,y)) {
        int best = 0, distance = 1<<30;
        for (int c=0;c<16;++c) {
            const int slot = pt.y*48+sp::formatSlot(pt.x,c);
            const auto argb = Shifter::stColorToArgb(pic.palette[slot]);
            const int r = int((argb>>16)&255)-(f.pen>>16);
            const int g = int((argb>>8)&255)-((f.pen>>8)&255);
            const int b = int(argb&255)-(f.pen&255);
            const int d = r*r*2+g*g*3+b*b;
            if (d<distance) { distance=d; best=c; }
        }
        auto* group = &pic.bitmap[(pt.y+1)*80+4*(pt.x/16)];
        const int bit = 0x8000>>(pt.x&15);
        for (int p=0;p<4;++p) group[p]=uint16_t((group[p]&~bit)|((best>>p&1)?bit:0));
    }
    f.lastX = x;
    f.lastY = y;
    f.view.decode();
    f.view.pixels();
    f.upload = true;
}
void preview(bool ready) {
    auto& f=files;
    auto& v=f.view;
    if (!ready) { ImGui::TextDisabled("Converting..."); return; }
    const float w = std::max(1.f,std::min(ImGui::GetContentRegionAvail().x,ImGui::GetIO().DisplaySize.y*0.72f));
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size(w,w*v.image.height/v.image.width);
    ImGui::Image((ImTextureID)(intptr_t)f.texture.tex,size);
    if (!f.opt.spectrum) return;
    if (ImGui::IsItemHovered()) {
        const auto mouse=ImGui::GetMousePos();
        const int x=std::clamp(int((mouse.x-origin.x)*320/w),0,319);
        const int y=std::clamp(int((mouse.y-origin.y)*199/size.y),0,198);
        if (ImGui::IsMouseClicked(1)) spectrumPen(x,y,false,true);
        else if (ImGui::IsMouseDown(0)) spectrumPen(x,y,ImGui::IsMouseClicked(0),false);
    } else f.lastX=-1;
    if (!ImGui::IsMouseDown(0)) f.lastX=-1;
    if (f.pen>=0) {
        ImGui::ColorButton("##pen",ImVec4((f.pen>>16)/255.f,((f.pen>>8)&255)/255.f,(f.pen&255)/255.f,1.f));
        ImGui::SameLine();
    }
    ImGui::TextWrapped("Right-click to sample. Draw with the nearest available colour.");
    if (!f.history.empty()) {
        if (ImGui::Button("Undo stroke")) {
            v.picture=f.history.back();
            f.history.pop_back();
            v.decode(); v.pixels(); f.upload=true;
        }
        ImGui::SameLine();
        ImGui::TextWrapped("Changing conversion settings resets strokes.");
    }
}
void controls() {
    auto& f=files;
    auto& o=f.opt;
    int mode=o.spectrum ? 3 : o.planes==4 ? 0 : o.planes==2 ? 1 : 2;
    ImGui::SetNextItemWidth(-1);
    if (ImGui::Combo("##format",&mode,"ST Low  /  320 x 200  /  16 colours\0ST Medium  /  640 x 200  /  4 colours\0ST High  /  640 x 400  /  Mono\0Spectrum 512  /  320 x 199\0")) {
        o.spectrum=mode==3;
        o.planes=mode==2 ? 1 : mode==1 ? 2 : 4;
        f.invalidate();
    }
    if (o.planes!=1 && ImGui::Checkbox("STE 4096",&o.ste)) f.invalidate();
    if (o.planes!=1) ImGui::SameLine();
    if (ImGui::Checkbox("Crop to fill",&o.crop)) f.invalidate();
    if (o.spectrum) {
        ImGui::SameLine();
        if (ImGui::Checkbox("SPC compatible",&o.spc)) f.invalidate();
        if (ImGui::Checkbox("Optimize registers",&o.optimize)) f.invalidate();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Fit each colour to the pixels that can use it along the scanline.");
    }
    if (ImGui::SliderInt("Dither",&o.dither,0,100,"%d%%")) f.invalidate();
    if (ImGui::SliderFloat("Zoom",&o.zoom,1,4,"%.2fx")) f.invalidate();
    float pan[]={o.x,o.y};
    if (ImGui::SliderFloat2("Pan",pan,-1,1,"%.2f")) {
        o.x=pan[0]; o.y=pan[1];
        f.invalidate();
    }
}
void spectrumActions(App& app) {
    auto& f=files;
    auto& pic=f.view.picture;
    if (ImGui::Button("Save SPU")) save(app,".SPU",sp::encodeSpu(pic));
    ImGui::SameLine();
    if (ImGui::Button("Save SPC")) {
        auto bytes=sp::encodeSpc(pic);
        if (bytes.empty()) f.status="Enable SPC compatible first. SPC reserves the last colour of each bank.";
        else save(app,".SPC",bytes);
    }
    ImGui::SameLine();
    if (pic.bitmap[0]==0x3542 && pic.bitmap[1]==0x4954) {
        ImGui::TextWrapped("Enhanced 5-bit preview. Change a conversion setting for a hardware palette.");
        return;
    }
    if (ImGui::Button("Save disk")) save(app,".st",sp::makeDisk(pic));
    const bool incompatible=sp::isSte(pic) && !enhanced(*app.machine);
    if (incompatible) ImGui::TextWrapped("Use an STE for this palette, or turn off STE 4096.");
    ImGui::BeginDisabled(incompatible);
    if (ImGui::Button("Boot picture...")) ImGui::OpenPopup("Restart Atari?");
    ImGui::EndDisabled();
    if (ImGui::BeginPopupModal("Restart Atari?",nullptr,ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("Save a new disk, replace drive A and restart the Atari?\nUnsaved work in RAM will be lost. Use a PAL colour display.");
        if (ImGui::Button("Save and restart")) {
            f.boot=save(app,".st",sp::makeDisk(pic));
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Keep running")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (!f.boot.empty()) ImGui::CloseCurrentPopup();
}
} // namespace

bool paintFileExtension(const std::string& ext) {
    if (ext.size()<2 || ext.front()!='.' || ext.find(',')!=std::string::npos) return false;
    return (std::string(",")+formats+",").find(","+ext.substr(1)+",")!=std::string::npos;
}
void requestPaintFile(App& app,const std::string& path) {
    files.path=path;
    files.open=true;
    if (!app.showPaint) showPanel(app,"paint");
    if (neost::log::verbose()) std::fprintf(stderr,"[paint] import %s\n",path.c_str());
}
std::string pollPaintFile(App& app) {
    if (std::exchange(files.choose,false)) {
        std::string path;
        const auto answer=neost::filedialog::open("Import picture",formats,"",path);
        app.emuNext=std::chrono::steady_clock::now();
        if (answer==neost::filedialog::Result::Selected) requestPaintFile(app,path);
        if (answer==neost::filedialog::Result::Unavailable)
            files.status="No file chooser available. Drop a picture on the window.";
    }
    return std::exchange(files.boot,{});
}
// Formats Degas et NEOchrome : une image des résolutions ST et les 16 couleurs de la palette
// ST ($FF8240, Bus::stPaletteWord). ST et STE : toujours. TT : modes ST basse, moyenne et
// haute ($FF8262 bits 10-8 = 0, 1, 2), où la palette ST est la banque TT choisie par $FF8263
// ([B] TT030 Hardware Reference Manual § III.8.1 et § V). Falcon : modes compatibles ST (dernière
// écriture en $FF8260), où le VIDEL lit ses registres ST de 12 bits ([D] Hatari videl.c @ a03cd7c3, [C] EmuTOS
// use_ste_palette : docs/FALCON_BRINGUP.md § VIDEL). Ailleurs (TT moyenne, basse 256 couleurs,
// haute 1280 × 960 ; modes Falcon), ni la géométrie ni la palette n'entrent dans ces formats.
// Rend la raison du refus, ou nullptr.
static const char* stFormatRefusal(App& app) {
    Machine& m=*app.machine;
    if (m.machineType()==MachineType::Tt) {
        const unsigned res=(m.bus.ttVideoMode()>>8)&7u;
        return res<=2 ? nullptr
                      : "Degas and NEOchrome pictures are ST low, medium or high resolution pictures. "
                        "Switch the TT to an ST resolution to import or export them.";
    }
    if (m.machineType()==MachineType::Falcon)
        return m.bus.videl().stCompatible() ? nullptr
                      : "Degas and NEOchrome pictures are ST low, medium or high resolution pictures. "
                        "Switch the Falcon to an ST-compatible mode to import or export them.";
    return nullptr;
}
static bool stPalette(App& app) { return stFormatRefusal(app)==nullptr; }
// Palette ST de 4096 couleurs (format STE) : STE et Mega STE ; TT, dont la conversion vers la
// banque TT garde les 12 bits ([B] TT030 HRM § V, Bus::wrShifter) ; Falcon, registres ST de
// 12 bits ([D] Hatari Videl_ColorReg_WriteWord @ a03cd7c3, cf. Videl::write8).
static bool palette4096(const Machine& m) {
    return enhanced(m) || m.machineType()==MachineType::Tt || m.machineType()==MachineType::Falcon;
}
bool drawPaintFiles(App& app,const Surface& target,bool drawing,Indexed& result) {
    auto& f=files;
    bool apply=false;
    ImGui::BeginDisabled(drawing);
    if (ImGui::Button("Import...")) f.choose=true;
    ImGui::SameLine();
    ImGui::BeginDisabled(!validTarget(target) || !stPalette(app));
    if (ImGui::Button("Export...")) ImGui::OpenPopup("Export picture");
    if (const char* why=stFormatRefusal(app)) theme::tooltip(why);
    if (ImGui::BeginPopup("Export picture")) {
        if (ImGui::MenuItem("Degas")) exportRam(app,target,false);
        if (ImGui::MenuItem("NEOchrome",nullptr,false,target.planes==4)) exportRam(app,target,true);
        ImGui::EndPopup();
    }
    ImGui::EndDisabled();
    ImGui::EndDisabled();
    if (f.open && !drawing && !app.panelFocus) {
        load(app,target);
        if (!f.error.empty()) std::fprintf(stderr,"[paint] %s\n",f.error.c_str());
        ImGui::OpenPopup(modal);
    }
    if (!ImGui::IsPopupOpen(modal) && !f.status.empty()) {
        ImGui::TextWrapped("%s",f.status.c_str());
        if (ImGui::SmallButton("Dismiss")) f.status.clear();
    }
    const auto display=ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize(ImVec2(std::min(640.f,display.x*.93f),std::min(814.f,display.y*.93f)),ImGuiCond_Appearing);
    if (!ImGui::BeginPopupModal(modal,nullptr)) {
        // Ne pas conserver un original de plusieurs dizaines de Mo après fermeture.
        f.source.reset();
        if (f.worker.valid() && f.worker.wait_for(std::chrono::seconds(0))==std::future_status::ready)
            f.worker.get();
        return false;
    }
    ImGui::TextWrapped("%s",fs::path(f.path).filename().string().c_str());
    if (!f.error.empty()) ImGui::TextWrapped("%s",f.error.c_str());
    if (f.source) {
        controls();
        pollConversion();
        const bool ready=!f.dirty && !f.worker.valid() && !f.view.argb.empty();
        preview(ready);
        if (ready) {
            if (f.opt.spectrum) spectrumActions(app);
            else {
                const bool fits=validTarget(target) && stPalette(app) && target.planes==f.opt.planes &&
                    (!f.opt.ste || palette4096(*app.machine) || f.opt.planes==1);
                ImGui::TextWrapped("Target $%06X, %d planes. Applying pauses the Atari and replaces pixels and palette.",
                                   unsigned(target.base),target.planes);
                if (const char* why=stFormatRefusal(app)) ImGui::TextWrapped("%s",why);
                else if (!fits) ImGui::TextWrapped("Match the current screen resolution and machine to apply.");
                ImGui::BeginDisabled(!fits);
                if (ImGui::Button("Apply to RAM")) {
                    result=f.view.indexed;
                    apply=true;
                    showPanel(app,"paint");
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndDisabled();
                ImGui::SameLine();
                if (ImGui::Button("Save Degas")) saveIndexed(app,f.view.indexed,false);
                if (f.opt.planes==4) {
                    ImGui::SameLine();
                    if (ImGui::Button("Save NEO")) saveIndexed(app,f.view.indexed,true);
                }
            }
            if (ImGui::Button("Save PNG")) {
                Bytes bytes;
                neost::png::encode(f.view.argb.data(),f.view.image.width,f.view.image.height,bytes);
                save(app,".png",bytes);
            }
            ImGui::SameLine();
        }
    }
    if (ImGui::Button("Close")) ImGui::CloseCurrentPopup();
    if (!f.status.empty()) ImGui::TextWrapped("%s",f.status.c_str());
    ImGui::EndPopup();
    return apply;
}
