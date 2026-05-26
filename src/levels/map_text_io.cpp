// File: src/levels/map_text_io.cpp
// Purpose: Parse and bake text-based map tile sections.

#include "levels/map_text_io.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <tuple>

namespace {

constexpr const char* kSparseSection = "[tiles_sparse]";
constexpr const char* kDenseSection = "[tiles_dense]";
constexpr const char* kVisualSection = "[tiles_visual]";
constexpr const char* kPaletteSection = "[tile_palette]";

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
    std::vector<bool> hasTileInRow(static_cast<size_t>(rows), false);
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
        hasTileInRow[static_cast<size_t>(row)] = true;
    }

    if (!foundSparseSection) {
        errorOut = "Missing " + std::string(kSparseSection) + " section.";
        return false;
    }
    if (entriesOut.empty()) {
        errorOut = "No sparse tile entries were found.";
        return false;
    }

    for (int row = 0; row < rows; ++row) {
        if (!hasTileInRow[static_cast<size_t>(row)]) {
            errorOut = "Row " + std::to_string(row) + " has no authored tiles. Full void rows are not allowed.";
            return false;
        }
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

bool parseDenseMatrix(
    const std::vector<std::string>& lines,
    int rows,
    int cols,
    std::vector<std::vector<int>>& outTiles,
    std::string& errorOut
) {
    bool inDense = false;
    bool foundDenseSection = false;
    std::vector<std::vector<int>> parsedRows;

    for (size_t i = 0; i < lines.size(); ++i) {
        const std::string lineNoComment = stripComment(lines[i]);
        const std::string rawLine = trim(lineNoComment);
        if (rawLine.empty()) {
            continue;
        }

        if (isSectionHeader(rawLine)) {
            inDense = (rawLine == kDenseSection);
            foundDenseSection = foundDenseSection || inDense;
            continue;
        }

        if (!inDense) {
            continue;
        }

        std::stringstream ss(rawLine);
        std::vector<int> rowValues;
        std::string token;
        while (ss >> token) {
            int value = 0;
            if (!parseIntToken(token, value)) {
                errorOut = "Invalid integer token in dense section at line " + std::to_string(i + 1);
                return false;
            }
            rowValues.push_back(value);
        }

        if (rowValues.empty()) {
            continue;
        }

        if (static_cast<int>(rowValues.size()) != cols) {
            errorOut = "Dense row width mismatch at line " + std::to_string(i + 1) +
                ". Expected " + std::to_string(cols) + " values.";
            return false;
        }
        parsedRows.push_back(std::move(rowValues));
    }

    if (!foundDenseSection) {
        errorOut = "Missing " + std::string(kDenseSection) + " section.";
        return false;
    }
    if (static_cast<int>(parsedRows.size()) != rows) {
        errorOut = "Dense row count mismatch. Expected " + std::to_string(rows) +
            ", got " + std::to_string(parsedRows.size()) + ".";
        return false;
    }

    outTiles = std::move(parsedRows);
    return true;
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

void writeDenseSection(std::ofstream& out, const std::vector<std::vector<int>>& dense) {
    out << kDenseSection << "\n";
    for (const auto& row : dense) {
        for (size_t i = 0; i < row.size(); ++i) {
            if (i > 0) {
                out << ' ';
            }
            out << row[i];
        }
        out << "\n";
    }
    out << "\n";
}

void writeVisualSection(std::ofstream& out, const std::vector<std::vector<int>>& dense, int voidTile) {
    out << kVisualSection << "\n";
    for (const auto& row : dense) {
        for (const int tile : row) {
            if (tile == voidTile) {
                out << "   ";
            } else {
                out << std::setw(3) << tile;
            }
        }
        out << "\n";
    }
}

void writePaletteSection(std::ofstream& out, const std::vector<std::string>& palettePaths) {
    out << "\n" << kPaletteSection << "\n";
    for (size_t i = 0; i < palettePaths.size(); ++i) {
        if (palettePaths[i].empty()) {
            continue;
        }
        out << i << "=" << palettePaths[i] << "\n";
    }
}

bool parsePaletteSection(
    const std::vector<std::string>& lines,
    std::vector<std::string>& outPalettePaths,
    std::string& errorOut
) {
    bool inPalette = false;
    bool foundPalette = false;
    std::vector<std::pair<int, std::string>> entries;

    for (size_t i = 0; i < lines.size(); ++i) {
        const std::string rawLine = trim(stripComment(lines[i]));
        if (rawLine.empty()) {
            continue;
        }

        if (isSectionHeader(rawLine)) {
            inPalette = (rawLine == kPaletteSection);
            foundPalette = foundPalette || inPalette;
            continue;
        }

        if (!inPalette) {
            continue;
        }

        const size_t eqPos = rawLine.find('=');
        if (eqPos == std::string::npos) {
            errorOut = "Invalid tile palette line at " + std::to_string(i + 1) + ". Expected tileType=path";
            return false;
        }

        const std::string left = rawLine.substr(0, eqPos);
        const std::string right = trim(rawLine.substr(eqPos + 1));
        int tileType = 0;
        if (!parseIntToken(left, tileType) || tileType < 0) {
            errorOut = "Invalid tile palette index at line " + std::to_string(i + 1);
            return false;
        }
        if (right.empty()) {
            errorOut = "Empty tile palette path at line " + std::to_string(i + 1);
            return false;
        }

        entries.push_back({tileType, right});
    }

    if (!foundPalette) {
        errorOut = "Missing " + std::string(kPaletteSection) + " section.";
        return false;
    }

    int maxType = -1;
    for (const auto& entry : entries) {
        maxType = std::max(maxType, entry.first);
    }
    outPalettePaths.assign(static_cast<size_t>(maxType + 1), "");
    for (const auto& entry : entries) {
        outPalettePaths[static_cast<size_t>(entry.first)] = entry.second;
    }

    return true;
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

bool loadDenseTilesFromFile(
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

    return parseDenseMatrix(lines, rows, cols, outTiles, errorOut);
}

bool loadTilePaletteFromFile(
    const std::string& path,
    std::vector<std::string>& outPalettePaths,
    std::string& errorOut
) {
    std::vector<std::string> lines;
    if (!readAllLines(path, lines, errorOut)) {
        return false;
    }
    return parsePaletteSection(lines, outPalettePaths, errorOut);
}

bool bakeMapFile(
    const std::string& path,
    int rows,
    int cols,
    int voidTile,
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

    const std::vector<std::vector<int>> dense = buildDenseFromSparse(entries, rows, cols, voidTile);

    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) {
        errorOut = "Failed to open map file for write: " + path;
        return false;
    }

    out << "# Auto-generated by MapBaker. Edit [tiles_sparse], then re-run MapBaker.\n\n";
    writeSparseSection(out, entries);
    writeDenseSection(out, dense);
    writeVisualSection(out, dense, voidTile);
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
    writeDenseSection(out, denseTiles);
    writeVisualSection(out, denseTiles, voidTile);
    return true;
}

bool writeMapFileFromDenseWithPalette(
    const std::string& path,
    const std::vector<std::vector<int>>& denseTiles,
    const std::vector<std::string>& palettePaths,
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
    writeDenseSection(out, denseTiles);
    writeVisualSection(out, denseTiles, voidTile);
    writePaletteSection(out, palettePaths);
    return true;
}

} // namespace map_text_io
