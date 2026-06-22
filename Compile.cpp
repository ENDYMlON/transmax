#include "Translator.h"
#include <fstream>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " <source.minic>\n";
        return 1;
    }

    std::ifstream in(argv[1]);
    if (!in) {
        std::cout << "Cannot open file " << argv[1] << "\n";
        return 1;
    }

    std::string baseName = argv[1];
    size_t dot = baseName.find_last_of('.');
    if (dot != std::string::npos) baseName = baseName.substr(0, dot);

    std::string atomFile = baseName + ".atom";
    std::string asmFile = baseName + ".asm";
    std::ofstream outAtom(atomFile);
    std::ofstream outAsm(asmFile);
    if (!outAtom || !outAsm) {
        std::cout << "Cannot create output files\n";
        return 1;
    }

    try {
        Translator translator(in);
        if (!translator.translate()) {
            std::cerr << "Translation failed\n";
            return 1;
        }
        translator.printAtoms(outAtom);
        translator.printTables(outAtom);
        translator.generateCode(outAsm);
        outAtom << std::flush;
        outAsm << std::flush;
        std::cout << "Translation successful.\n";
        std::cout << "Atoms:   " << atomFile << "\n";
        std::cout << "ASM:     " << asmFile << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Caught exception: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}