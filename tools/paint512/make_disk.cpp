// Pilote de test : lire un SPU, appeler makeDisk et écrire l'image .ST.
#include "util/SpectrumDisk.hpp"

#include <array>
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    using namespace neost::spectrum512;
    if (argc != 3) {
        std::cerr << "Usage: make_disk input.spu output.st\n";
        return 2;
    }

    std::array<uint8_t, kSpuSize> spu;
    std::ifstream input(argv[1], std::ios::binary);
    Picture picture;
    if (!input.read(reinterpret_cast<char*>(spu.data()), spu.size()) ||
        input.peek() != std::char_traits<char>::eof() ||
        !decodeSpu(spu.data(), spu.size(), picture)) {
        std::cerr << "Invalid SPU file: " << argv[1] << '\n';
        return 1;
    }

    const auto disk = makeDisk(picture);
    std::ofstream output(argv[2], std::ios::binary);
    output.write(reinterpret_cast<const char*>(disk.data()), disk.size());
    output.close();
    if (!output) {
        std::cerr << "Cannot write disk image: " << argv[2] << '\n';
        return 1;
    }
}
