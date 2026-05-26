// File: src/levels/map_baker.cpp
// Purpose: CLI helper that expands sparse map definitions into dense/visual sections.

#include "core/config.h"
#include "levels/map_text_io.h"

#include <iostream>
#include <string>

namespace {

bool parseArgInt(const char* value, int& out) {
    try {
        size_t consumed = 0;
        const int parsed = std::stoi(value, &consumed, 10);
        if (consumed != std::string(value).size()) {
            return false;
        }
        out = parsed;
        return true;
    } catch (...) {
        return false;
    }
}

void printUsage() {
    std::cout
        << "Usage: MapBaker <map-file-path> [rows cols]\n"
        << "Example: MapBaker src/maps/tutorial_island.txt\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 2 && argc != 4) {
        printUsage();
        return 1;
    }

    const std::string mapPath = argv[1];

    int rows = MAP_ROWS;
    int cols = MAP_COLS;
    if (argc == 4) {
        if (!parseArgInt(argv[2], rows) || !parseArgInt(argv[3], cols) || rows <= 0 || cols <= 0) {
            std::cerr << "Invalid rows/cols arguments.\n";
            printUsage();
            return 1;
        }
    }

    std::string error;
    if (!map_text_io::bakeMapFile(mapPath, rows, cols, VOID_TILE, error)) {
        std::cerr << "Map bake failed: " << error << "\n";
        return 1;
    }

    std::cout << "Map baked successfully: " << mapPath << "\n";
    return 0;
}
