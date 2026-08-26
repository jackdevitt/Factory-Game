#pragma once
#include <SDL3/SDL.h>

enum class PanelSide { Full, Left, Right };

struct SlotRef {
    Inventory* inventory = nullptr;
    int index = -1;

    bool isValid() const {
        return inventory != nullptr && index != -1;
    }
};

struct Panel {
    virtual ~Panel() = default;

    virtual void draw(SDL_Renderer* r, const SDL_FRect& contentArea, Uint8 button, float mouseX, float mouseY, PanelSide side) = 0;

    virtual SlotRef findSlot(const SDL_FRect& contentArea, PanelSide side, float mouseX, float mouseY) {
        return SlotRef{nullptr, -1};
    }

protected:

    static SDL_FRect resolveBounds(const SDL_FRect& contentArea, PanelSide side, float gap = 20.0f) {
        if (side == PanelSide::Full) {
            return contentArea;
        }

        float halfWidth = (contentArea.w - gap) / 2.0f;
        if (side == PanelSide::Left) {
            return { contentArea.x, contentArea.y, halfWidth, contentArea.h };
        } else if (side == PanelSide::Right) {
            return { contentArea.x + halfWidth + gap, contentArea.y, halfWidth, contentArea.h };
        } else {
            return { 0.0f, 0.0f, 0.0f, 0.0f };
        }    
    }
};