// File: src/render/sprite_sheet.cpp
// Purpose: Sprite sheet loading and teardown helpers.

#include "render/sprite_sheet.h"

// Purpose: Load a BMP sprite sheet and compute frame metadata.
// Params: renderer - SDL renderer used to create textures; path - BMP file path;
//         frameCount - number of frames in the strip; outSheet - output metadata.
// Returns: true when loading succeeds, false otherwise.
bool loadSpriteSheet(SDL_Renderer* renderer, const char* path, int frameCount, SpriteSheet& outSheet) {
    // Load bitmap from disk.
    SDL_Surface* surface = SDL_LoadBMP(path);
    if (!surface) {
        SDL_Log("Failed to load BMP %s: %s", path, SDL_GetError());
        return false;
    }

    // Derive frame dimensions from the source surface.
    outSheet.textureWidth = surface->w;
    outSheet.textureHeight = surface->h;
    outSheet.frameCount = frameCount;
    outSheet.frameWidth = surface->w / frameCount;
    outSheet.frameHeight = surface->h;

    // Create a GPU texture and release the CPU surface.
    outSheet.texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);

    if (!outSheet.texture) {
        SDL_Log("Failed to create texture %s: %s", path, SDL_GetError());
        return false;
    }

    return true;
}

// Purpose: Destroy the texture and clear sprite sheet metadata.
// Params: sheet - sprite sheet to release.
void destroySpriteSheet(SpriteSheet& sheet) {
    // Release the texture, then clear metadata.
    if (sheet.texture) {
        SDL_DestroyTexture(sheet.texture);
        sheet.texture = nullptr;
    }

    sheet.textureWidth = 0;
    sheet.textureHeight = 0;
    sheet.frameCount = 0;
    sheet.frameWidth = 0;
    sheet.frameHeight = 0;
}
