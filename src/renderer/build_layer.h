#pragma once

#include "layer.h"
#include "entities/buildings/building.h"
#include "entities/buildings/building_registry.h"
#include "entities/entity.h"
#include "assets/sprite/collision_type.h"
#include "assets/sprite/sprite_registry.h"
#include <SDL3/SDL.h>
#include <vector>
#include <cmath>
#include <string>
#include <sstream>

struct BuildMenuItem {
    std::string id;
    std::string displayName;
    SDL_FRect rowRect;
    SDL_FRect previewRect;
};

class BuildLayer : public Layer {
public:
    BuildLayer() {
        order = 3;
    }

    ~BuildLayer() {
        delete hologram;
    }

    bool isMenuOpen() const { return menuOpen; }
    bool isPlacing() const { return hologram != nullptr; }

    std::vector<std::string> getAllBuildingIds() const {
        std::vector<std::string> result;
        for (auto& [id, info] : building_registry::all()) {
            result.push_back(id);
        }
        return result;
    }

    void toggleMenu() {
        if (menuOpen || hologram) {
            menuOpen = false;
            delete hologram;
            hologram = nullptr;
        } else {
            menuOpen = true;
        }
    }

    void selectBuilding(const std::string& id) {
        const BuildingInfo* info = building_registry::getInfo(id);
        if (!info) return;

        delete hologram;
        currentId = id;
        hologram = building_registry::create(id, coordinate{0.0f, 0.0f});
        menuOpen = false;
    }

    void rotate() {
        if (hologram) hologram->rotate();
    }

    // Call from wherever you handle mouse movement while placing.
    void updateHologram(float mouseTileX, float mouseTileY) {
        if (!hologram) return;

        hologram->tileX = std::round(mouseTileX);
        hologram->tileY = std::round(mouseTileY);
        hologram->calculateDepth();

        canPlace = checkCanPlace(hologram->tileX, hologram->tileY);
    }

    // Single entry point for left click - call this regardless of whether
    // the menu or the hologram is currently active; it dispatches correctly.
    // mouseScreenX/Y should be raw window pixel coordinates (not tile coords).
    void handleClick(float mouseScreenX, float mouseScreenY) {
        if (menuOpen) {
            handleMenuClick(mouseScreenX, mouseScreenY);
        } else if (isPlacing()) {
            tryPlace();
        }
    }

    bool tryPlace() {
        if (!hologram || !canPlace) return false;

        building* placed = hologram;

        game_state::map.items.push_back(placed);

        for (const auto& itemCost : placed->cost) {
            game_state::inventory.removeItem(itemCost.itemId, itemCost.amount);
        }

        hologram = building_registry::create(currentId, coordinate{ placed->tileX, placed->tileY });

        return true;
    }

    void render() override {
        if (menuOpen) {
            renderMenu();
        } else if (hologram) {
            renderHologram();
        }
    }

private:
    bool menuOpen = false;
    bool canPlace = false;
    std::string currentId;
    building* hologram = nullptr;

    std::vector<BuildMenuItem> layoutMenuItems() const {
        std::vector<BuildMenuItem> items;

        const float rowWidth   = 320.0f;
        const float rowHeight  = 90.0f;
        const float padding    = 8.0f;
        const float startX     = 20.0f;
        const float startY     = 20.0f;
        const float previewSize = 74.0f;

        float y = startY;
        for (auto& [id, info] : building_registry::all()) {
            SDL_FRect rowRect = { startX, y, rowWidth, rowHeight };
            SDL_FRect previewRect = { startX + 8.0f, y + 8.0f, previewSize, previewSize };
            items.push_back(BuildMenuItem{ id, info.displayName, rowRect, previewRect });
            y += rowHeight + padding;
        }
        return items;
    }

    void handleMenuClick(float mouseX, float mouseY) {
        auto items = layoutMenuItems();
        for (auto& item : items) {
            SDL_FRect& r = item.rowRect;
            bool inside = mouseX >= r.x && mouseX <= r.x + r.w &&
                          mouseY >= r.y && mouseY <= r.y + r.h;
            if (inside) {
                selectBuilding(item.id);
                return;
            }
        }
    }

    std::string formatCost(const std::vector<ItemCost>& cost) const {
        std::ostringstream oss;
        for (size_t i = 0; i < cost.size(); ++i) {
            if (i > 0) oss << ", ";
            oss << cost[i].itemId << " x" << cost[i].amount;
        }
        return oss.str();
    }

    void renderMenu() {
        SDL_Renderer* renderer = sprite_registry::getRenderer();
        auto items = layoutMenuItems();

        for (auto& item : items) {
            const BuildingInfo* info = building_registry::getInfo(item.id);
            if (!info) continue;

            // Row background
            SDL_SetRenderDrawColor(renderer, 40, 40, 40, 220);
            SDL_RenderFillRect(renderer, &item.rowRect);
            SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255);
            SDL_RenderRect(renderer, &item.rowRect);

            // Preview panel background
            SDL_SetRenderDrawColor(renderer, 20, 20, 20, 255);
            SDL_RenderFillRect(renderer, &item.previewRect);
            SDL_SetRenderDrawColor(renderer, 120, 120, 120, 255);
            SDL_RenderRect(renderer, &item.previewRect);

            // Sprite preview - FRONT_LEFT orientation (row 0), first frame (column 0)
            const SpriteData& data = sprite_registry::get(item.id);
            if (data.texture) {
                SDL_FRect srcRect = {
                    0.0f,
                    0.0f, // row 0 = FRONT_LEFT
                    static_cast<float>(data.frameWidth),
                    static_cast<float>(data.frameHeight)
                };

                float scale = std::min(
                    item.previewRect.w / data.frameWidth,
                    item.previewRect.h / data.frameHeight
                );
                float drawW = data.frameWidth * scale;
                float drawH = data.frameHeight * scale;

                SDL_FRect dstRect = {
                    item.previewRect.x + (item.previewRect.w - drawW) / 2.0f,
                    item.previewRect.y + (item.previewRect.h - drawH) / 2.0f,
                    drawW,
                    drawH
                };

                SDL_RenderTexture(renderer, data.texture, &srcRect, &dstRect);
            }

            // Text info to the right of the preview
            float textX = item.previewRect.x + item.previewRect.w + 12.0f;
            float textY = item.rowRect.y + 10.0f;

            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            SDL_RenderDebugText(renderer, textX, textY, item.displayName.c_str());

            std::string sizeStr = "Size: " + std::to_string(static_cast<int>(data.footprintTiles.x)) +
                                   "x" + std::to_string(static_cast<int>(data.footprintTiles.y));
            SDL_RenderDebugText(renderer, textX, textY + 16.0f, sizeStr.c_str());

            std::string costStr = "Cost: " + formatCost(info->cost);
            SDL_RenderDebugText(renderer, textX, textY + 32.0f, costStr.c_str());
        }
    }

    void renderHologram() {
        SDL_Color tint = canPlace ? SDL_Color{80, 255, 80, 180} : SDL_Color{255, 80, 80, 180};

        SDL_Texture* tex = hologram->sprite->texture;
        Uint8 origR, origG, origB, origA;
        SDL_GetTextureColorMod(tex, &origR, &origG, &origB);
        SDL_GetTextureAlphaMod(tex, &origA);

        SDL_SetTextureColorMod(tex, tint.r, tint.g, tint.b);
        SDL_SetTextureAlphaMod(tex, tint.a);

        hologram->draw(game_state::player->tileX, game_state::player->tileY);

        SDL_SetTextureColorMod(tex, origR, origG, origB);
        SDL_SetTextureAlphaMod(tex, origA);
    }

    bool checkCanPlace(float tX, float tY) const {
        if (!hologram->canPlaceAt(tX, tY)) return false;

        if (!game_state::inventory.hasItems(hologram->cost)) return false;

        SDL_FRect a = {
            tX + hologram->collisionBoxTiles.x,
            tY + hologram->collisionBoxTiles.y,
            hologram->collisionBoxTiles.w,
            hologram->collisionBoxTiles.h
        };

        for (entity* other : game_state::map.items) {
            if (other == hologram) continue;
            if (other->collision == CollisionType::None) continue;

            SDL_FRect b = {
                other->tileX + other->collisionBoxTiles.x,
                other->tileY + other->collisionBoxTiles.y,
                other->collisionBoxTiles.w,
                other->collisionBoxTiles.h
            };

            bool overlap = a.x < b.x + b.w && a.x + a.w > b.x &&
                           a.y < b.y + b.h && a.y + a.h > b.y;
            if (overlap) return false;
        }
        return true;
    }
};