// File: src/levels/map_text_io.h
// Purpose: Read and bake text map files with sparse, dense, and visual sections.

#pragma once

#include <string>
#include <vector>

namespace map_text_io {

// Purpose: Load the [tiles_dense] section from a map text file.
// Params:
//   path - map file path.
//   rows/cols - expected matrix dimensions.
//   outTiles - output matrix when parsing succeeds.
//   errorOut - parse failure details.
// Returns: true when a valid dense matrix is loaded.
bool loadDenseTilesFromFile(
    const std::string& path,
    int rows,
    int cols,
    std::vector<std::vector<int>>& outTiles,
    std::string& errorOut
);

// Purpose: Load optional tile palette mapping from a map text file.
// Params:
//   path - map file path.
//   outPalettePaths - output tileType-indexed palette paths.
//   errorOut - parse failure details.
// Returns: true when [tile_palette] exists and parses successfully.
bool loadTilePaletteFromFile(
    const std::string& path,
    std::vector<std::string>& outPalettePaths,
    std::string& errorOut
);

// Purpose: Parse [tiles_sparse] and regenerate [tiles_dense]/[tiles_visual].
// Params:
//   path - map file path to rewrite.
//   rows/cols - matrix dimensions to generate.
//   voidTile - implicit void value (usually -1).
//   errorOut - parse or write failure details.
// Returns: true when file is successfully rewritten.
bool bakeMapFile(
    const std::string& path,
    int rows,
    int cols,
    int voidTile,
    std::string& errorOut
);

// Purpose: Write sparse/dense/visual sections from an in-memory dense tile matrix.
// Params:
//   path - output map file path.
//   denseTiles - full tile matrix.
//   voidTile - value used to represent void cells.
//   errorOut - write/validation failure details.
// Returns: true when file is written successfully.
bool writeMapFileFromDense(
    const std::string& path,
    const std::vector<std::vector<int>>& denseTiles,
    int voidTile,
    std::string& errorOut
);

// Purpose: Same as writeMapFileFromDense, with tileType to image-path metadata.
// Params:
//   palettePaths - tileType-indexed relative image paths.
bool writeMapFileFromDenseWithPalette(
    const std::string& path,
    const std::vector<std::vector<int>>& denseTiles,
    const std::vector<std::string>& palettePaths,
    int voidTile,
    std::string& errorOut
);

} // namespace map_text_io
