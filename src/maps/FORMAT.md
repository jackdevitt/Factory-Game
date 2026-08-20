# Map Text Format

`src/maps/*.txt` stores terrain as sparse text data. Runtime code expands that sparse data into a dense `MAP_ROWS x MAP_COLS` tile grid.

## File format

Map files currently use one authored section:

- `[tiles_sparse]`: one `col,row,tileType` entry per non-void tile

Rules:

- Coordinates are zero-based.
- `tileType` must be a non-negative integer.
- Coordinates must stay within the active map bounds.
- Any tile not listed in `[tiles_sparse]` is treated as `VOID_TILE` at runtime.

Example:

```txt
[tiles_sparse]
4,0,1
5,0,1
6,0,2
4,1,1
6,1,2
```

## MapBaker.exe

`MapBaker.exe` is an offline command-line helper built with the project. It is not used by the running game.

What it does:

- validates that a map file parses correctly
- checks that coordinates stay inside the requested row/column bounds
- rewrites the file into canonical sorted `[tiles_sparse]` order

Typical usage:

```powershell
.\output\MapBaker.exe src\maps\tutorial_island.txt
.\output\MapBaker.exe src\maps\tutorial_archipelago.txt
```

Optional dimensions:

```powershell
.\output\MapBaker.exe src\maps\my_level.txt 20 20
```

Recommended workflow:

1. Edit or export a sparse map file.
2. Run `MapBaker.exe` if you want validation and normalized ordering.
3. Launch `FactoryGame`.

## Map Creator Export

Map creator mode exports to `src/maps/map_creator_export.txt`.

- The export uses the same `[tiles_sparse]` format described above.
- The export only contains terrain tile data.
- The debug level `map_creator_export` loads that same file directly.
- You can still run `MapBaker.exe` on the exported file if you want validation and canonical ordering.
