// File: src/render/sprite_sheet.h
// Purpose: Sprite sheet data and load/unload helpers.

#pragma once

#include <SDL3/SDL.h>
#include "sprite_sheet_struct.h"

// Purpose: Load a BMP sprite sheet and compute frame metadata.
// Params: renderer - SDL renderer used to create textures; path - BMP file path;
//         frameCount - number of frames in the strip; outSheet - output metadata.
// Returns: true when loading succeeds, false otherwise.
bool loadSpriteSheet(SDL_Renderer* renderer, const char* path, int frameCount, SpriteSheet& outSheet);

// Purpose: Destroy the texture and clear sprite sheet metadata.
// Params: sheet - sprite sheet to release.
void destroySpriteSheet(SpriteSheet& sheet);
