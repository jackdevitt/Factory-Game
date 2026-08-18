#pragma once

#include "layer.h"
#include "entities/buildings/building.h"
#include "entities/buildings/building_registry.h"
#include "layer_manager.h"
#include "assets/sprite/collision_type.h"
#include "assets/sprite/sprite_registry.h"
#include "assets/font/font_registry.h"
#include "core/config.h"
#include <SDL3/SDL.h>
#include <vector>
#include <string>
#include <cmath>

class PlacementLayer : public Layer {
public:
    PlacementLayer() {
        order = 4;
    }

    ~PlacementLayer() {
        delete hologram;
    }

    void onInit(const std::vector<std::any>& args) override {
        if (args.empty()) {
            return;
        }

        const std::string* id = std::any_cast<std::string>(&args[0]);
        if (!id) {
            return;
        }

        startPlacing(*id);

        float mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);
        auto [tileX, tileY] = screenToWorld(mouseX, mouseY, game_state::player->tileX, game_state::player->tileY);
        updateHologram(tileX, tileY);
    }

    void startPlacing(const std::string& id) {
        const BuildingInfo* info = building_registry::getInfo(id);
        if (!info) return;

        delete hologram;
        currentId = id;
        hologram = building_registry::create(id, coordinate{0.0f, 0.0f});
        canPlace = false;
    }

    void cancel() {
        delete hologram;
        hologram = nullptr;
        currentId.clear();
        canPlace = false;
    }

    void rotate() {
        if (hologram) hologram->rotate();
    }

    void handleMouseMotion(float mouseX, float mouseY) override {
        SDL_FPoint worldPos = screenToWorld(
            mouseX, mouseY,
            game_state::player->tileX, game_state::player->tileY
        );
        updateHologram(worldPos.x, worldPos.y);
    }

    void updateHologram(float mouseTileX, float mouseTileY) {
        if (!hologram) return;

        hologram->tileX = std::round(mouseTileX);
        hologram->tileY = std::round(mouseTileY);
        hologram->calculateDepth();

        canPlace = getPlacementBlockReason(hologram->tileX, hologram->tileY).empty();
    }

    void handleMouseButton(Uint8 button, float mouseX, float mouseY) override {
        if (button == SDL_BUTTON_LEFT) {
            tryPlace();
        } else if (button == SDL_BUTTON_RIGHT) {
            event_registry::invoke("toggle_placement");
        }
    }

    bool tryPlace() {
        if (!hologram) return false;

        if (!canPlace) {
            std::string reason = getPlacementBlockReason(hologram->tileX, hologram->tileY);
            showFailMessage(reason.empty() ? "Cannot place here" : reason);
            return false;
        }

        building* placed = hologram;

        game_state::map.items.push_back(placed);

        for (const auto& itemCost : placed->cost) {
            game_state::inventory.removeItem(itemCost.itemId, itemCost.amount);
        }

        hologram = building_registry::create(currentId, coordinate{ placed->tileX, placed->tileY });
        canPlace = false;

        return true;
    }

    void render() override {
        if (hologram) {
            renderHologram();
            renderResourceBar();
        }
        renderFailMessage();
    }

private:
    building* hologram = nullptr;
    std::string currentId;
    bool canPlace = false;

    std::string failMessage;
    Uint64 failMessageExpireTicks = 0;

    void showFailMessage(const std::string& reason) {
        failMessage = reason;
        failMessageExpireTicks = SDL_GetTicks() + 2500; // visible for 2.5s
    }

    void renderFailMessage() {
        if (failMessage.empty()) return;
        if (SDL_GetTicks() >= failMessageExpireTicks) return;

        SDL_Renderer* renderer = sprite_registry::getRenderer();
        font_registry::drawText(
            renderer, "ui", failMessage,
            WINDOW_WIDTH / 2.0f, 50.0f,
            SDL_Color{ 230, 60, 60, 255 }
        );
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

    void renderResourceBar() {
        SDL_Renderer* renderer = sprite_registry::getRenderer();
        const auto& cost = hologram->cost;
        if (cost.empty()) return;

        const float iconSize     = 48.0f;
        const float padding      = 24.0f;
        const float bottomMargin = 60.0f;
        const float textGap      = 6.0f;

        float totalWidth = cost.size() * iconSize + (cost.size() - 1) * padding;
        float startX = (WINDOW_WIDTH - totalWidth) / 2.0f;
        float iconY  = WINDOW_HEIGHT - bottomMargin - iconSize;

        float x = startX;
        for (const auto& itemCost : cost) {
            SDL_FRect iconRect = { x, iconY, iconSize, iconSize };

            SDL_SetRenderDrawColor(renderer, 20, 20, 20, 220);
            SDL_RenderFillRect(renderer, &iconRect);
            SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);
            SDL_RenderRect(renderer, &iconRect);

            std::string iconKey = itemCost.itemId;
            if (sprite_registry::has(iconKey)) {
                const SpriteData& data = sprite_registry::get(iconKey);
                if (data.texture) {
                    SDL_FRect srcRect = {
                        0.0f, 0.0f,
                        static_cast<float>(data.frameWidth),
                        static_cast<float>(data.frameHeight)
                    };
                    float scale = std::min(iconSize / data.frameWidth, iconSize / data.frameHeight);
                    float drawW = data.frameWidth * scale;
                    float drawH = data.frameHeight * scale;
                    SDL_FRect dstRect = {
                        iconRect.x + (iconSize - drawW) / 2.0f,
                        iconRect.y + (iconSize - drawH) / 2.0f,
                        drawW, drawH
                    };
                    SDL_RenderTexture(renderer, data.texture, &srcRect, &dstRect);
                }
            }

            int total = 0;
            auto it = game_state::inventory.itemMap.find(itemCost.itemId);
            if (it != game_state::inventory.itemMap.end()) {
                total = it->second.total;
            }

            bool afford = total >= itemCost.amount;
            SDL_Color color = afford ? SDL_Color{80, 220, 80, 255} : SDL_Color{220, 60, 60, 255};

            std::string label = std::to_string(total) + "/" + std::to_string(itemCost.amount);
            float textCenterX = iconRect.x + iconSize / 2.0f;
            float textCenterY = iconY + iconSize + textGap + 8.0f;

            font_registry::drawText(renderer, "ui_small", label, textCenterX, textCenterY, color);

            x += iconSize + padding;
        }
    }

    std::string getPlacementBlockReason(float tX, float tY) const {
        if (!hologram->canPlaceAt(tX, tY)) {
            return "Cannot build here";
        }

        if (!game_state::inventory.hasItems(hologram->cost)) {
            return "Not enough resources";
        }

        float hw = hologram->footprintTiles.x * hologram->hitboxScalar.x;
        float hh = hologram->footprintTiles.y * hologram->hitboxScalar.y;
        float hx = tX - hw + hologram->hitboxTransform.x;
        float hy = tY - hh + 0.5f + hologram->hitboxTransform.y;

        SDL_FRect a = { hx, hy, hw, hh };

        for (entity* other : game_state::map.items) {
            if (other == hologram) continue;
            if (other->collision == CollisionType::None) continue;

            float ow = other->footprintTiles.x * other->hitboxScalar.x;
            float oh = other->footprintTiles.y * other->hitboxScalar.y;
            float ox = other->tileX - ow + other->hitboxTransform.x;
            float oy = other->tileY - oh + 0.5f + other->hitboxTransform.y;

            SDL_FRect b = { ox, oy, ow, oh };

            bool overlap = a.x < b.x + b.w && a.x + a.w > b.x &&
                        a.y < b.y + b.h && a.y + a.h > b.y;
            if (overlap) {
                return "Space is occupied";
            }
        }

        return "";
    }
};