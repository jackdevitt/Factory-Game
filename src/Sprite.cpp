#include <string>
#include <iostream>
#include "Sprite.h"

SDL_Texture* initImage(SDL_Renderer* renderer, const std::string& file, float* width, float* height) {
    std::string path = "images/" + file + ".bmp";

    SDL_Surface* surface = SDL_LoadBMP(path.c_str());
    if (!surface) {
        std::cerr << "Could not load " << file << ".bmp surface: " 
                  << SDL_GetError() << std::endl;
        return nullptr;
    }
    *width = surface->w;
    *height = surface->h;

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture) {
        std::cerr << "Could not create texture from " << file << ".bmp: " 
                  << SDL_GetError() << std::endl;
        SDL_DestroySurface(surface);
        return nullptr;
    }

    SDL_DestroySurface(surface);
    return texture;
}


Sprite::Sprite(SDL_Renderer* renderer, const std::string& file, int frameCount, int framePerRow, float widthPerFrame, float heightPerFrame, float frameDuration) {
    texture = initImage(renderer, file, &width, &height);
    if (!texture) {
        std::cerr << "Failed to initialize sprite: " << file << std::endl;
    }

    this->frameCount = frameCount;
    this->framePerRow = framePerRow;
    this->framePerCol = framePerCol;
    this->widthPerFrame = widthPerFrame;
    this->heightPerFrame = heightPerFrame;
    this->frameDuration = 1.0f/frameDuration;
}

Sprite::~Sprite() {
    if (texture) {
        SDL_DestroyTexture(texture);
    }
}

void Sprite::draw(SDL_Renderer* renderer, float deltaTime, int playerXMovement, int playerYMovement) {
    if (!texture) {
        std::cout << "Null texture error";
        return;
    }

    if (playerXMovement != 0 || playerYMovement != 0) {
        animationTimer += deltaTime;
        if (animationTimer >= frameDuration) {
            animationTimer -= frameDuration;
            frameIndex++;
            frameIndex = frameIndex % frameCount;
        }
    } else {
        frameIndex = 0;
    }

    if (playerXMovement != 0) {
        if (playerXMovement == -1) {
            flip = SDL_FLIP_HORIZONTAL;
        } else {
            flip = SDL_FLIP_NONE;
        }
    }

    SDL_FRect rect {xPos, yPos, widthPerFrame, heightPerFrame};
    SDL_FRect frameRect {(float)((frameIndex % framePerRow) * widthPerFrame), (float)((frameIndex / framePerRow) * heightPerFrame), widthPerFrame, heightPerFrame};
    SDL_RenderTextureRotated(renderer, texture, &frameRect, &rect, 0.0, nullptr, flip);
}