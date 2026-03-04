#pragma once
#include <SDL3/SDL.h>
#include <string>

class Sprite {
public:
    float xPos = 0;
    float yPos = 0;
    float width = 0;
    float height = 0;
    SDL_Texture* texture = nullptr;

    Sprite(SDL_Renderer* renderer, const std::string& file);

    // Destructor
    ~Sprite();

    // Draw the sprite
    void draw(SDL_Renderer* renderer) const;
};

SDL_Texture* initImage(SDL_Renderer* renderer, const std::string& file, float* width, float* height);