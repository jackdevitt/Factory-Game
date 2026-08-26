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
        Layout layout = computeLayout(contentArea, side);
        const SDL_FRect& bounds = layout.bounds;

        SDL_SetRenderDrawColor(r, 18, 18, 22, 235);
        SDL_RenderFillRect(r, &bounds);
        SDL_SetRenderDrawColor(r, 90, 90, 100, 255);
        SDL_RenderRect(r, &bounds);

        const int totalSlots = game_state::inventory.capacity;

        for (int i = 0; i < totalSlots; ++i) {
            int col = i % layout.maxCols;
            int row = i / layout.maxCols;

            float x = bounds.x + padding + col * (layout.slotSize + padding);
            float y = bounds.y + padding + row * (layout.slotSize + padding);
            if (y + layout.slotSize > bounds.y + bounds.h) break;

            SDL_FRect slot = { x, y, layout.slotSize, layout.slotSize };
            bool hovered = mouseX >= x && mouseX <= x + layout.slotSize &&
                           mouseY >= y && mouseY <= y + layout.slotSize;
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
                    SDL_FRect spriteRect = { x + pad, y + pad, layout.slotSize - pad * 2, layout.slotSize - pad * 2 };
                    SDL_RenderTexture(r, sprite.texture, nullptr, &spriteRect);
                }
                std::string qtyText = "x" + std::to_string(item->quantity);
                font_registry::drawTextRight(r, "ui_small", qtyText,
                    x + layout.slotSize - 4.0f, y + layout.slotSize - 4.0f);
            }
        }
    }


    SlotRef findSlot(const SDL_FRect& contentArea, PanelSide side, float mouseX, float mouseY) override {
        Layout layout = computeLayout(contentArea, side);
        const SDL_FRect& bounds = layout.bounds;

        if (mouseX < bounds.x + padding || mouseY < bounds.y + padding) return SlotRef{nullptr, -1};

        int col = static_cast<int>((mouseX - bounds.x - padding) / (layout.slotSize + padding));
        int row = static_cast<int>((mouseY - bounds.y - padding) / (layout.slotSize + padding));
        if (col < 0 || col >= layout.maxCols || row < 0) return SlotRef{nullptr, -1};

        float cellX = bounds.x + padding + col * (layout.slotSize + padding);
        float cellY = bounds.y + padding + row * (layout.slotSize + padding);
        if (mouseX > cellX + layout.slotSize || mouseY > cellY + layout.slotSize) return SlotRef{nullptr, -1};

        int index = row * layout.maxCols + col;
        if (index < 0 || index >= game_state::inventory.capacity) return SlotRef{nullptr, -1};
        if (cellY + layout.slotSize > bounds.y + bounds.h) return SlotRef{nullptr, -1};

        return SlotRef{&game_state::inventory, index};
    }

private:
    static constexpr float padding = 10.0f;
    static constexpr float slotTarget = 95.0f;

    struct Layout {
        SDL_FRect bounds;
        int maxCols;
        float slotSize;
    };

    Layout computeLayout(const SDL_FRect& contentArea, PanelSide side) const {
        SDL_FRect bounds = resolveBounds(contentArea, side);
        int maxCols = std::max(1, (int)((bounds.w - padding) / (slotTarget + padding)));
        float slotSize = (bounds.w - padding * (maxCols + 1)) / maxCols;
        return { bounds, maxCols, slotSize };
    }
};