// File: src/renderer/inventory/inventory_grid_panel.h
#pragma once
#include "panel.h"
#include "assets/font/font_registry.h"
#include "assets/sprite/sprite_registry.h"
#include "core/game_state.h"
#include <algorithm>
#include <string>

struct InventoryGridPanel : Panel {
    void draw(SDL_Renderer* r, const SDL_FRect& contentArea, Uint8 button, float mouseX, float mouseY, PanelSide side) override {
        SDL_FRect bounds = resolveBounds(contentArea, side);

        SDL_SetRenderDrawColor(r, 18, 18, 22, 235);
        SDL_RenderFillRect(r, &bounds);
        SDL_SetRenderDrawColor(r, 90, 90, 100, 255);
        SDL_RenderRect(r, &bounds);

        const int totalSlots = game_state::inventory.capacity;
        const float padding = 10.0f;
        const float slotTarget = 95.0f;

        int maxCols = std::max(1, (int)((bounds.w - padding) / (slotTarget + padding)));
        const float slotSize = (bounds.w - padding * (maxCols + 1)) / maxCols;

        for (int i = 0; i < totalSlots; ++i) {
            int col = i % maxCols;
            int row = i / maxCols;

            float x = bounds.x + padding + col * (slotSize + padding);
            float y = bounds.y + padding + row * (slotSize + padding);
            if (y + slotSize > bounds.y + bounds.h) break;

            SDL_FRect slot = { x, y, slotSize, slotSize };
            bool hovered = mouseX >= x && mouseX <= x + slotSize &&
                           mouseY >= y && mouseY <= y + slotSize;

            const auto& slotData = game_state::inventory.slots[i];
            bool occupied = slotData.has_value();

            SDL_Color slotBg = hovered ? SDL_Color{55, 60, 70, 255} : SDL_Color{34, 36, 42, 220};
            SDL_Color slotBorder = hovered ? SDL_Color{140, 180, 255, 255} : SDL_Color{70, 72, 80, 255};

            SDL_SetRenderDrawColor(r, slotBg.r, slotBg.g, slotBg.b, slotBg.a);
            SDL_RenderFillRect(r, &slot);
            SDL_SetRenderDrawColor(r, slotBorder.r, slotBorder.g, slotBorder.b, slotBorder.a);
            SDL_RenderRect(r, &slot);

            if (occupied) {
                const auto& item = *slotData;
                auto& sprite = sprite_registry::get(item->id);
                if (sprite.texture) {
                    float pad = 6.0f;
                    SDL_FRect spriteRect = { x + pad, y + pad, slotSize - pad * 2, slotSize - pad * 2 };
                    SDL_RenderTexture(r, sprite.texture, nullptr, &spriteRect);
                }
                std::string qtyText = "x" + std::to_string(item->quantity);
                font_registry::drawTextRight(r, "ui_small", qtyText,
                    x + slotSize - 4.0f, y + slotSize - 4.0f);
            }
        }
    }
};