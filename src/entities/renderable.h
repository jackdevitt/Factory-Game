#pragma once

#include "core/config.h"
#include "math/iso_math.h"
#include "math/coordinate.h"

#include <SDL3/SDL_image.h>
#include <SDL3/SDL.h>

#include <cmath>

class renderable {
public:

    int frameHeight = 0;
    int frameWidth = 0;
    SDL_FPoint drawOffsetPx = {0.0f, 0.0f};
    SDL_Texture* texture = nullptr;
    SDL_FPoint drawSize = {0.0f, 0.0f};

    int frameIndex = 0;
    int animationKey = 0;

    SDL_Renderer* renderer;

    float drawHeight;

    renderable(SDL_Renderer* renderer, SDL_Texture* texture, SDL_FPoint drawOffsetPx, int frameWidth, int frameHeight, float drawHeight) {
        this->renderer = renderer;
        this->texture = texture;
        this->drawOffsetPx.x = std::round(drawOffsetPx.x);
        this->drawOffsetPx.y = std::round(drawOffsetPx.y);
        this->frameWidth = frameWidth;
        this->frameHeight = frameHeight;

        this->drawHeight = drawHeight;

        if (drawHeight != 0) {
            float aspectRatio = static_cast<float>(frameWidth) / static_cast<float>(frameHeight);
            drawSize = { drawHeight * aspectRatio, drawHeight };
            this->drawOffsetPx.y += (static_cast<float>(frameHeight) - drawHeight);
        }
    }

    virtual void draw(float tileX, float tileY, float cameraX, float cameraY) {

        SDL_FRect srcRect;
        srcRect.x = static_cast<float>(frameIndex * frameWidth);
        srcRect.y = static_cast<float>(frameHeight * animationKey);
        srcRect.w = static_cast<float>(frameWidth);
        srcRect.h = static_cast<float>(frameHeight);

        SDL_FPoint screenPos = worldToScreen(tileX, tileY, cameraX, cameraY);

        float drawW = drawSize.x > 0.0f ? drawSize.x : static_cast<float>(frameWidth);
        float drawH = drawSize.y > 0.0f ? drawSize.y : static_cast<float>(frameHeight);

        float baseCenterX = screenPos.x + WINDOW_WIDTH  / 2.0f;
        float baseCenterY = screenPos.y + WINDOW_HEIGHT / 2.0f;

        float staticOffsetX = -(drawW / 2.0f) + drawOffsetPx.x;
        float staticOffsetY = -drawH + (TILE_HEIGHT / 2.0f) + drawOffsetPx.y;

        SDL_FRect dstRect;
        dstRect.w = drawW;
        dstRect.h = drawH;
        dstRect.x = std::round(baseCenterX + staticOffsetX);
        dstRect.y = std::round(baseCenterY + staticOffsetY);

        SDL_RenderTexture(renderer, texture, &srcRect, &dstRect);
    }
};