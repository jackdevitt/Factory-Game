// File: src/levels/map_text_io.h
// Purpose: Read and bake sparse-only text map files.

#pragma once

#include <string>
#include <vector>

namespace map_text_io {

// Purpose: Load [tiles_sparse] and expand it to a dense matrix in memory.
// Params:
//   path - map file path.
//   rows/cols - expected matrix dimensions.
//   outTiles - output matrix when parsing succeeds.
//   errorOut - parse failure details.
// Returns: true when sparse entries parse successfully.
bool loadTilesFromFile(
    const std::string& path,
    int rows,
    int cols,
    std::vector<std::vector<int>>& outTiles,
    std::string& errorOut
);

// Purpose: Parse and rewrite [tiles_sparse] in canonical sorted order.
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

// Purpose: Write [tiles_sparse] from an in-memory dense tile matrix.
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

} // namespace map_text_io
