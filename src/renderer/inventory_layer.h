// File: src/renderer/inventory_layer.h
#pragma once
#include "renderer/layer.h"

struct InventoryLayer : Layer {
    InventoryLayer() {
        order = 1; 
    }
    void render(App& app) override {
        SDL_Renderer* r = app.renderer;

        float mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);

        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 160);
        SDL_FRect bg = { 0, 0, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT };
        SDL_RenderFillRect(r, &bg);

        const float panelW = WINDOW_WIDTH * 0.5f;
        const float panelH = WINDOW_HEIGHT * 0.8f;
        const float panelX = (WINDOW_WIDTH - panelW) / 2.0f;
        const float panelY = (WINDOW_HEIGHT - panelH) / 2.0f;

        SDL_SetRenderDrawColor(r, 20, 20, 30, 200);
        SDL_FRect panel = { panelX, panelY, panelW, panelH };
        SDL_RenderFillRect(r, &panel);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);

        const int cols = 5, rows = 5;
        const float padding = 12.0f;
        const float slotSize = std::min(
            (panelW - padding * (cols + 1)) / cols,
            (panelH - padding * (rows + 1)) / rows
        );

        const float gridW = cols * slotSize + (cols - 1) * padding;
        const float gridH = rows * slotSize + (rows - 1) * padding;
        const float startX = panelX + (panelW - gridW) / 2.0f;
        const float startY = panelY + (panelH - gridH) / 2.0f;

        for (int i = 0; i < cols * rows; ++i) {
            float x = startX + (i % cols) * (slotSize + padding);
            float y = startY + (i / cols) * (slotSize + padding);
            SDL_FRect slot = { x, y, slotSize, slotSize };

            bool hovered = mouseX >= x && mouseX <= x + slotSize &&
                        mouseY >= y && mouseY <= y + slotSize;

            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(r, 60, 60, 80, 180);
            SDL_RenderFillRect(r, &slot);
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);

            if (hovered) {
                SDL_SetRenderDrawColor(r, 80, 140, 255, 255);
                SDL_RenderRect(r, &slot);
            }
        }
    }
};