// File: src/assets/sprite_sheet.cpp
// Purpose: Sprite sheet loading and teardown helpers.

#include <SDL3/SDL_image.h>
#include "assets/sprite_sheet.h"

// Purpose: Load a BMP sprite sheet and compute frame metadata.
// Params: renderer - SDL renderer used to create textures; path - BMP file path;
//         frameCount - number of frames in the strip; outSheet - output metadata.
// Returns: true when loading succeeds, false otherwise.
bool loadSpriteSheet(SDL_Renderer* renderer, SpriteSheet& outSheet) {

    // Upload texture directly to GPU.
    outSheet.texture = IMG_LoadTexture(renderer, ("images/" + outSheet.spriteKey).c_str());

    if (!outSheet.texture) {
        SDL_Log("Failed to load texture %s: %s", outSheet.spriteKey.c_str(), SDL_GetError());
        return false;
    }

    float textureWidth = 0.0f, textureHeight = 0.0f;
    //Get dimensions of image
    SDL_GetTextureSize(outSheet.texture, &textureWidth, &textureHeight);

    outSheet.frameWidth = textureWidth / outSheet.framesPerRow;
    outSheet.frameHeight = textureHeight / (outSheet.frameCount / outSheet.framesPerRow);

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

    sheet.spriteKey = nullptr;
    sheet.frameCount = 1;
    sheet.framesPerRow = 1;
    sheet.frameHeight = 0;
    sheet.frameWidth = 0;
    sheet.drawOffsetPx = {0.0f, 0.0f};
    sheet.footprintTiles = {1.0f, 1.0f};
    sheet.collisionBoxTiles = {0.0f, 0.0f, 0.0f, 0.0f};
    sheet.collision = CollisionType::None;
}
