# Map Text Format

Map files live in `maps/` and use three sections:

- `[tiles_sparse]` (authored): only real tiles as `col,row,tileType`.
- `[tiles_dense]` (generated): full matrix including `-1` void tiles.
- `[tiles_visual]` (generated): human-readable view with blank void spaces.

`FactoryGame` loads `[tiles_dense]` at runtime.

## Authoring workflow

1. Edit only `[tiles_sparse]`.
2. Run `MapBaker` to regenerate dense/visual sections.
3. Launch the game.

## Sparse section rules

- Coordinates are zero-based.
- `tileType` must be non-negative.
- Coordinates must be inside map bounds (`MAP_ROWS` x `MAP_COLS` by default).
- Full void rows are rejected (every row must have at least one authored tile).

Example:

```txt
[tiles_sparse]
4,0,1
5,0,1
6,0,2
4,1,1
6,1,2
```

## Bake command

```powershell
.\output\MapBaker.exe maps\tutorial_island.txt
.\output\MapBaker.exe maps\tutorial_archipelago.txt
```

Optional dimensions:

```powershell
.\output\MapBaker.exe maps\my_level.txt 20 20
```
