# Map Text Format

Map files live in `src/maps/` and use three sections:

- `[tiles_sparse]` (authored): only real tiles as `col,row,tileType`.
- `[tiles_dense]` (generated): full matrix including `-1` void tiles.
- `[tiles_visual]` (generated): human-readable view with blank void spaces.
- `[tile_palette]` (optional/generated): tileType-to-image-path mapping.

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

Optional palette example:

```txt
[tile_palette]
0=environment/tiles/tile1.png
1=environment/tiles/tile2.png
2=environment/objects/Rock1(1x1).png
```

## Bake command

```powershell
.\output\MapBaker.exe src\maps\tutorial_island.txt
.\output\MapBaker.exe src\maps\tutorial_archipelago.txt
```

Optional dimensions:

```powershell
.\output\MapBaker.exe src\maps\my_level.txt 20 20
```

## In-Game Map Creator Export

Map creator mode exports `map_creator_export.txt` at repo root.
That file already follows this same section format and can be moved into `src/maps/` as needed.
