// Cent vérifications du catalogue et du choix du programme sur disquette synthétique.
#include "FatImage.hpp"
#include <cstdio>

namespace {
struct Checks {
    int count = 0, failed = 0;
    void operator()(const std::string& label, bool pass) {
        ++count;
        if (!pass) {
            ++failed;
            std::fprintf(stderr, "[catalog] FAIL %03d %s\n", count, label.c_str());
        }
    }
};

// 1–25. Géométrie, erreurs de lecture et dernier secteur partiellement utilisé.
void rootCases(Checks& check) {
    neost::FloppyCatalog cat;
    auto bpb = [&](int pos, int value, bool expected) {
        FatImage f;
        f.img[pos] = uint8_t(value);
        if (pos != 13 && pos != 16) f.img[pos+1] = uint8_t(value >> 8);
        f.bootable();
        check("BPB " + std::to_string(pos) + "=" + std::to_string(value),
              f.catalog(cat) == expected && cat.bootable);
    };
    for (int n : {0, 511, 512, 513}) bpb(11,n,n == 512);
    for (int n : {0, 1, 2, 4, 8, 9}) bpb(13,n,n >= 1 && n <= 8);
    for (int n : {0, 1, 2, 3}) bpb(16,n,n == 1 || n == 2);
    for (int n : {15, 16, 512, 513}) bpb(17,n,n >= 16 && n <= 512);
    for (int n : {0, 1, 16, 17}) bpb(22,n,n == 1 || n == 16);
    FatImage f;
    check("missing boot resets catalog", !f.catalog(cat,0) && !cat.bootable && cat.root.empty());
    f.img[17] = 17;
    for (int i = 0; i < 16; ++i) f.file("INFO","TXT");
    f.file("LAST","APP");
    f.file("GHOST","PRG");
    check("root padding ignored", f.pick() == "A:\\LAST.APP");
    check("unreadable root leaves no candidates", !f.catalog(cat,8) && cat.root.empty());
}

// 26–50. Noms courts, attributs et détection du pilote EtherNEC.
void nameCases(Checks& check) {
    for (unsigned char c : {0, 1, 9, 10, 13, 31, 34, 42, 47, 58, 60, 62, 63, 92, 124}) {
        FatImage f;
        f.file("GAME","PRG");
        f.img[FatImage::kRoot+2] = c;
        check("invalid name byte " + std::to_string(c), f.pick().empty());
    }
    FatImage f;
    f.file("","PRG");
    check("empty stem", f.pick().empty());
    auto* entry = f.img.data() + FatImage::kRoot;
    FatImage::entry(entry,"game","prg",32,2);
    check("lowercase name", f.pick() == "A:\\GAME.PRG");
    for (int attr : {1, 2, 4, 8, 15, 32}) {
        entry[11] = uint8_t(attr);
        check("attributes " + std::to_string(attr), f.pick().empty() == bool(attr & 8));
    }
    FatImage::entry(entry,"enec","xif",32,2);
    check("lowercase network driver", f.netDriver() == "ENEC.XIF");
    FatImage::entry(entry,"aUto","",16,2);
    FatImage::entry(f.img.data()+FatImage::kData,"enec","stx",32,3);
    check("driver in mixed-case AUTO", f.netDriver() == "ENEC.STX");
}

// 51–75. Deux programmes empêchent la sélection par défaut de masquer une erreur de #Z.
void desktopCases(Checks& check) {
    const std::string line = "#Z 00 A:\\TWO.PRG@";
    auto run = [&](const std::string& label, const std::string& text, bool valid, const char* stem = "DESKTOP") {
        FatImage f;
        f.file("ONE","APP");
        f.file("TWO","PRG");
        f.text(stem,"INF",text);
        check(label, f.pick() == (valid ? "A:\\TWO.PRG" : ""));
    };
    run("CR", "#a\r"+line,true);
    run("LF", "#a\n"+line,true);
    run("CRLF", "#a\r\n"+line,true);
    run("embedded", "x"+line,false);
    run("leading space", " "+line,false);
    run("after NUL", std::string(1,'\0')+"\n"+line,false);
    run("lowercase INF",line,true,"desktop");
    run("mixed-case INF",line,true,"NewDesk");
    run("wrong disk","#Z 01 B:\\TWO.PRG@",false);
    run("relative","#Z 01 TWO.PRG@",false);
    run("missing file","#Z 01 A:\\ONE.PRG@",false);
    run("wrong folder","#Z 01 A:\\DIR\\TWO.PRG@",false);
    run("lowercase path","#Z 01 a:\\two.prg@",true);
    run("letters in type","#Z XY A:\\TWO.PRG@",false);
    run("negative type","#Z -1 A:\\TWO.PRG@",false);
    run("space in type","#Z  1 A:\\TWO.PRG@",false);
    run("separator missing","#Z 010A:\\TWO.PRG@",false);
    run("split prefix","#Z 00\nA:\\TWO.PRG@",false);
    run("empty directive","#Z ",false);
    run("empty path","#Z 00 @",false);
    run("split path","#Z 00 A:\\TWO.\rPRG@",false);
    run("second line terminator",line.substr(0,line.size()-1)+"\n@",false);
    run("trailing fields",line+" 00 01",true);
    run("sector boundary",std::string(508,'x')+"\n"+line,true);
    run("last cluster byte",std::string(1023-line.size(),'x')+"\n"+line,true);
}

// 76–100. Chaînes FAT12, lecture fragmentée et choix entre plusieurs programmes.
void chainCases(Checks& check) {
    for (int marker : {0,1,2,0xff0,0xff6,0xff7,0xff8,0xff9,0xfff}) {
        FatImage f;
        f.folder("DIR","PLAY");
        for (int i = 3; i < 32; ++i) f.img[FatImage::kData+i*32] = 0xe5;
        f.fat(2,marker);
        check("folder link "+std::to_string(marker), f.pick() == (marker >= 0xff8 ? "A:\\DIR\\PLAY.PRG" : ""));
    }
    for (int c : {0,1,0xff0,0xff7,0xfff}) {
        FatImage f;
        f.folder("GOOD","PLAY");
        f.folder("BAD","NEXT");
        f.img[FatImage::kRoot+58] = uint8_t(c);
        f.img[FatImage::kRoot+59] = uint8_t(c >> 8);
        check("folder start "+std::to_string(c), f.pick().empty());
    }
    for (int link : {0,1,2,5,0xff7,0xfff}) {
        FatImage f;
        f.text("DESKTOP","INF",std::string(1024,' '));
        f.img[FatImage::kRoot+28] = 32; // 1 056 octets annoncés
        f.fat(2,link);
        f.file("ONE","PRG");
        f.file("TWO","APP");
        const std::string line = "#Z 00 A:\\TWO.APP@";
        const int offset = FatImage::kData + (link == 5 ? 3072 : 0);
        std::memcpy(f.img.data()+offset,line.data(),line.size());
        f.img[FatImage::kData+1023] = '\n';
        f.fat(5,0xfff);
        check("INF link "+std::to_string(link), f.pick() == (link == 5 ? "A:\\TWO.APP" : ""));
    }
    FatImage f;
    f.file("STAR","PRG");
    f.file("START","TOS");
    check("equal prefixes", f.pick("Star.st").empty());
    check("longest prefix", f.pick("Starter") == "A:\\START.TOS");
    check("short hint", f.pick("St").empty());
    f.folder("GAME","PLAY");
    check("root ambiguity blocks folder", f.pick().empty());
    f.text("NEWDESK","INF","#Z 01 A:\\GAME\\PLAY.PRG@");
    check("explicit choice beats hint", f.pick("Starter") == "A:\\GAME\\PLAY.PRG");
}
} // namespace

int testCatalogBoundaries() {
    Checks check;
    rootCases(check);
    nameCases(check);
    desktopCases(check);
    chainCases(check);
    if (check.count != 100) ++check.failed;
    std::printf("[catalog] %d cases, %d FAIL\n", check.count, check.failed);
    return check.failed;
}
