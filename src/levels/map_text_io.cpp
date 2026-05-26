// File: src/levels/map_text_io.cpp
// Purpose: Parse and bake sparse-only text map files.

#include "levels/map_text_io.h"
#include "core/config.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <tuple>

namespace {

constexpr const char* kSparseSection = "[tiles_sparse]";
struct SparseEntry {
    int col = 0;
    int row = 0;
    int tile = 0;
};

std::string trim(std::string value) {
    const std::string bom = "\xEF\xBB\xBF";
    if (value.rfind(bom, 0) == 0) {
        value.erase(0, bom.size());
    }

    auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), notSpace));
    value.erase(std::find_if(value.rbegin(), value.rend(), notSpace).base(), value.end());
    return value;
}

std::string stripComment(const std::string& line) {
    const size_t commentPos = line.find('#');
    if (commentPos == std::string::npos) {
        return line;
    }
    return line.substr(0, commentPos);
}

bool isSectionHeader(const std::string& line) {
    return line.size() >= 3 && line.front() == '[' && line.back() == ']';
}

bool parseIntToken(const std::string& token, int& valueOut) {
    std::string trimmed = trim(token);
    if (trimmed.empty()) {
        return false;
    }

    size_t consumed = 0;
    try {
        const int parsed = std::stoi(trimmed, &consumed, 10);
        if (consumed != trimmed.size()) {
            return false;
        }
        valueOut = parsed;
        return true;
    } catch (...) {
        return false;
    }
}

bool readAllLines(const std::string& path, std::vector<std::string>& linesOut, std::string& errorOut) {
    std::ifstream input(path);
    if (!input.is_open()) {
        errorOut = "Unable to open file: " + path;
        return false;
    }

    linesOut.clear();
    std::string line;
    while (std::getline(input, line)) {
        linesOut.push_back(line);
    }

    return true;
}

bool parseSparseEntries(
    const std::vector<std::string>& lines,
    int rows,
    int cols,
    std::vector<SparseEntry>& entriesOut,
    std::string& errorOut
) {
    bool inSparse = false;
    bool foundSparseSection = false;
    entriesOut.clear();

    for (size_t i = 0; i < lines.size(); ++i) {
        const std::string rawLine = trim(stripComment(lines[i]));
        if (rawLine.empty()) {
            continue;
        }

        if (isSectionHeader(rawLine)) {
            inSparse = (rawLine == kSparseSection);
            foundSparseSection = foundSparseSection || inSparse;
            continue;
        }

        if (!inSparse) {
            continue;
        }

        std::stringstream ss(rawLine);
        std::string tokenCol;
        std::string tokenRow;
        std::string tokenTile;

        if (!std::getline(ss, tokenCol, ',') ||
            !std::getline(ss, tokenRow, ',') ||
            !std::getline(ss, tokenTile)) {
            errorOut = "Invalid sparse line format at line " + std::to_string(i + 1) +
                ": expected col,row,tileType";
            return false;
        }

        int col = 0;
        int row = 0;
        int tile = 0;
        if (!parseIntToken(tokenCol, col) ||
            !parseIntToken(tokenRow, row) ||
            !parseIntToken(tokenTile, tile)) {
            errorOut = "Invalid integer token at line " + std::to_string(i + 1);
            return false;
        }

        if (tile < 0) {
            errorOut = "Sparse tiles must be non-negative. Line " + std::to_string(i + 1);
            return false;
        }
        if (row < 0 || row >= rows || col < 0 || col >= cols) {
            errorOut = "Sparse coordinate out of bounds at line " + std::to_string(i + 1);
            return false;
        }

        entriesOut.push_back({col, row, tile});
    }

    if (!foundSparseSection) {
        errorOut = "Missing " + std::string(kSparseSection) + " section.";
        return false;
    }
    if (entriesOut.empty()) {
        errorOut = "No sparse tile entries were found.";
        return false;
    }

    return true;
}

std::vector<std::vector<int>> buildDenseFromSparse(
    const std::vector<SparseEntry>& entries,
    int rows,
    int cols,
    int voidTile
) {
    std::vector<std::vector<int>> dense(static_cast<size_t>(rows), std::vector<int>(static_cast<size_t>(cols), voidTile));
    for (const auto& entry : entries) {
        dense[static_cast<size_t>(entry.row)][static_cast<size_t>(entry.col)] = entry.tile;
    }
    return dense;
}

void writeSparseSection(std::ofstream& out, std::vector<SparseEntry> entries) {
    std::sort(entries.begin(), entries.end(), [](const SparseEntry& a, const SparseEntry& b) {
        return std::tie(a.row, a.col, a.tile) < std::tie(b.row, b.col, b.tile);
    });

    out << kSparseSection << "\n";
    for (const auto& entry : entries) {
        out << entry.col << "," << entry.row << "," << entry.tile << "\n";
    }
    out << "\n";
}

std::vector<SparseEntry> buildSparseFromDense(const std::vector<std::vector<int>>& dense, int voidTile) {
    std::vector<SparseEntry> entries;
    for (size_t row = 0; row < dense.size(); ++row) {
        const auto& rowValues = dense[row];
        for (size_t col = 0; col < rowValues.size(); ++col) {
            const int tile = rowValues[col];
            if (tile == voidTile) {
                continue;
            }
            entries.push_back({static_cast<int>(col), static_cast<int>(row), tile});
        }
    }
    return entries;
}

bool validateDenseRectangular(
    const std::vector<std::vector<int>>& denseTiles,
    std::string& errorOut
) {
    if (denseTiles.empty()) {
        errorOut = "Dense tile matrix is empty.";
        return false;
    }
    const size_t cols = denseTiles.front().size();
    if (cols == 0) {
        errorOut = "Dense tile matrix has zero columns.";
        return false;
    }

    for (size_t row = 0; row < denseTiles.size(); ++row) {
        if (denseTiles[row].size() != cols) {
            errorOut = "Dense tile matrix is not rectangular at row " + std::to_string(row) + ".";
            return false;
        }
    }

    return true;
}

} // namespace

namespace map_text_io {

bool loadTilesFromFile(
    const std::string& path,
    int rows,
    int cols,
    std::vector<std::vector<int>>& outTiles,
    std::string& errorOut
) {
    std::vector<std::string> lines;
    if (!readAllLines(path, lines, errorOut)) {
        return false;
    }

    std::vector<SparseEntry> entries;
    if (!parseSparseEntries(lines, rows, cols, entries, errorOut)) {
        return false;
    }

    outTiles = buildDenseFromSparse(entries, rows, cols, VOID_TILE);
    return true;
}

bool bakeMapFile(
    const std::string& path,
    int rows,
    int cols,
    int voidTile,
    std::string& errorOut
) {
    (void)voidTile;

    std::vector<std::string> lines;
    if (!readAllLines(path, lines, errorOut)) {
        return false;
    }

    std::vector<SparseEntry> entries;
    if (!parseSparseEntries(lines, rows, cols, entries, errorOut)) {
        return false;
    }

    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) {
        errorOut = "Failed to open map file for write: " + path;
        return false;
    }

    out << "# Auto-generated by MapBaker. Edit [tiles_sparse], then re-run MapBaker.\n\n";
    writeSparseSection(out, entries);
    return true;
}

bool writeMapFileFromDense(
    const std::string& path,
    const std::vector<std::vector<int>>& denseTiles,
    int voidTile,
    std::string& errorOut
) {
    if (!validateDenseRectangular(denseTiles, errorOut)) {
        return false;
    }

    std::vector<SparseEntry> sparse = buildSparseFromDense(denseTiles, voidTile);

    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) {
        errorOut = "Failed to open map file for write: " + path;
        return false;
    }

    out << "# Auto-generated by MapCreator export.\n\n";
    writeSparseSection(out, sparse);
    return true;
}

} // namespace map_text_io
