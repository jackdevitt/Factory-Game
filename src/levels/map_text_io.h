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

} // namespace map_text_io
