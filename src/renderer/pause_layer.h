// File: src/renderer/pause_layer.h
#pragma once
#include "renderer/layer.h"
#include "assets/font/font_registry.h"
#include "events/event_registry.h"
#include "core/game_state.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_ttf.h>
#include <vector>
#include <string>
#include <cmath>

struct PauseLayer : Layer {
    PauseLayer() {
        order = 2; 
    }

    struct MenuItem {
        std::string label;
        float animOffset = 0.0f;
        float animTimer = 0.0f;
        bool animDone = false;
    };

    std::vector<MenuItem> items = {
        { "Resume" },
        { "Settings" },
        { "Exit to Title" },
        { "Exit Game" }
    };

    float openTimer = 0.0f;
    bool initialized = false;

    const float ITEM_SPACING = 70.0f;
    const float ANIM_DURATION = 0.3f;
    const float ANIM_STAGGER = 0.08f;
    const float ANIM_SLIDE = 30.0f;

    void onInit(const std::vector<std::any>& args) override {
        (void)args;
        openTimer = 0.0f;
        for (auto& item : items) {
            item.animTimer = 0.0f;
            item.animDone = false;
            item.animOffset = ANIM_SLIDE;
        }
        game_state::paused = true;
    }

    void onExit(const std::vector<std::any>& args) override {
        (void)args;
        game_state::paused = false;
    }

    void render() override {
        SDL_Renderer* r = game_state::renderer;

        float mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);

        const float dt = 1.0f / 60.0f;
        openTimer += dt;

        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 180);
        SDL_FRect bg = {0, 0, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT};
        SDL_RenderFillRect(r, &bg);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);

        const float centerX = WINDOW_WIDTH / 2.0f;
        const float totalH = items.size() * ITEM_SPACING;
        float startY = (WINDOW_HEIGHT - totalH) / 2.0f;

        for (int i = 0; i < (int)items.size(); ++i) {
            auto& item = items[i];

            float staggeredTime = openTimer - i * ANIM_STAGGER;
            if (staggeredTime < 0.0f) {
                staggeredTime = 0.0f;
            }

            float t = staggeredTime / ANIM_DURATION;
            if (t > 1.0f) {
                t = 1.0f;
            }

            float eased = 1.0f - std::pow(1.0f - t, 3.0f);
            float slideOffset = ANIM_SLIDE * (1.0f - eased);
            float alpha = eased;

            float itemY = startY + i * ITEM_SPACING;
            float drawX = centerX;
            float drawY = itemY + slideOffset;

            TTF_Font* font = font_registry::get("ui_large");
            int textW = 0, textH = 0;
            if (font) TTF_GetStringSize(font, item.label.c_str(), 0, &textW, &textH);

            bool hovered = mouseX >= drawX - textW / 2.0f &&
                           mouseX <= drawX + textW / 2.0f &&
                           mouseY >= drawY - textH / 2.0f &&
                           mouseY <= drawY + textH / 2.0f;

            SDL_Color color = hovered
                ? SDL_Color{ 120, 180, 255, (Uint8)(alpha * 255)}
                : SDL_Color{ 220, 220, 220, (Uint8)(alpha * 255)};

            font_registry::drawText(r, "ui_large", item.label, drawX, drawY, color);

            Uint32 mouseState = SDL_GetMouseState(nullptr, nullptr);
            if (hovered && (mouseState & SDL_BUTTON_LMASK)) {
                if (item.label == "Resume") {
                    event_registry::invoke("toggle_pause");
                } else if (item.label == "Exit Game") {
                    game_state::running = false;
                }
            }
        }
    }
};