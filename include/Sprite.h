#pragma once
#include <SDL3/SDL.h>
#include <string>

class Sprite {
public:
    int frameCount = 0;
    int framePerRow = 0;
    int framePerCol = 0;
    float widthPerFrame = 0;
    float heightPerFrame = 0;
    float frameDuration = 0;
    float animationTimer = 0;
    SDL_FlipMode flip = SDL_FLIP_NONE;
    int frameIndex = 0;
    float xPos = 0;
    float yPos = 0;
    float width = 0;
    float height = 0;
    SDL_Texture* texture = nullptr;

    Sprite(SDL_Renderer* renderer, const std::string& file, int frameCount, int framePerRow, float widthPerFrame, float heightPerFrame, float frameDuration);

    // Destructor
    ~Sprite();

    // Draw the sprite
    void draw(SDL_Renderer* renderer, float deltaTime, int playerXMovement, int playerYMovement);
};

SDL_Texture* initImage(SDL_Renderer* renderer, const std::string& file, float* width, float* height);