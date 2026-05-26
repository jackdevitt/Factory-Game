# Map Text Format

Map files live in `src/maps/` and use a single section:

- `[tiles_sparse]`: authored map entries as `col,row,tileType`.

At runtime, `FactoryGame` expands sparse entries to a dense in-memory matrix using `MAP_ROWS` x `MAP_COLS`.

## Authoring workflow

1. Edit `[tiles_sparse]`.
2. Optionally run `MapBaker` to validate/canonicalize ordering.
3. Launch the game.

## Sparse section rules

- Coordinates are zero-based.
- `tileType` must be non-negative.
- Coordinates must be inside map bounds (`MAP_ROWS` x `MAP_COLS` by default).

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
.\output\MapBaker.exe src\maps\tutorial_island.txt
.\output\MapBaker.exe src\maps\tutorial_archipelago.txt
```

Optional dimensions:

```powershell
.\output\MapBaker.exe src\maps\my_level.txt 20 20
```

## In-Game Map Creator Export

Map creator mode exports `map_creator_export.txt` at repo root.
That file follows the same sparse-only format and can be moved into `src/maps/` as needed.
