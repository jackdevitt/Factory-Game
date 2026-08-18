#pragma once

#include "layer.h"
#include "entities/buildings/building.h"
#include "entities/buildings/building_registry.h"
#include "assets/sprite/sprite_registry.h"
#include "core/config.h"
#include <SDL3/SDL.h>
#include <vector>
#include <set>
#include <string>
#include <sstream>
#include <functional>
#include <algorithm>

struct BuildMenuItem {
    std::string id;         // registry key - used for building_registry::create()/getInfo()
    std::string spriteId;   // the building's own entity id - used for sprite lookups
    std::string displayName;
    SDL_FRect slotRect;
    SDL_FRect iconRect;
};

struct BuildTab {
    std::string label;
    SDL_FRect rect;
};

class BuildLayer : public Layer {
public:
    BuildLayer() {
        order = 3;
    }

    std::function<void(const std::string&)> onSelect;

    void handleMouseButton(Uint8 button, float mouseX, float mouseY) override {
        if (button == SDL_BUTTON_LEFT) {
            auto tabs = layoutTabs();
            for (auto& tab : tabs) {
                if (inside(tab.rect, mouseX, mouseY)) {
                    activeGroup = tab.label;
                    return;
                }
            }

            auto items = layoutMenuItems();
            for (auto& item : items) {
                if (inside(item.slotRect, mouseX, mouseY)) {
                    if (onSelect) onSelect(item.id);
                    return;
                }
            }
        }
    }

    void render() override {
        SDL_Renderer* renderer = sprite_registry::getRenderer();

        float mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

        auto items = layoutMenuItems();

        SDL_FRect panelRect = { 0.0f, getSlotY(),
                                 static_cast<float>(WINDOW_WIDTH),
                                 static_cast<float>(WINDOW_HEIGHT) - getSlotY() };
        SDL_SetRenderDrawColor(renderer, 18, 18, 22, 215);
        SDL_RenderFillRect(renderer, &panelRect);
        SDL_SetRenderDrawColor(renderer, 90, 90, 100, 255);
        SDL_RenderRect(renderer, &panelRect);

        const BuildMenuItem* hovered = nullptr;

        for (auto& item : items) {
            bool isHovered = inside(item.slotRect, mouseX, mouseY);
            if (isHovered) hovered = &item;

            SDL_Color slotBg = isHovered ? SDL_Color{55, 60, 70, 255} : SDL_Color{34, 36, 42, 255};
            SDL_Color slotBorder = isHovered ? SDL_Color{140, 180, 255, 255} : SDL_Color{70, 72, 80, 255};

            SDL_SetRenderDrawColor(renderer, slotBg.r, slotBg.g, slotBg.b, slotBg.a);
            SDL_RenderFillRect(renderer, &item.slotRect);
            SDL_SetRenderDrawColor(renderer, slotBorder.r, slotBorder.g, slotBorder.b, slotBorder.a);
            SDL_RenderRect(renderer, &item.slotRect);

            if (sprite_registry::has(item.spriteId)) {
                const SpriteData& data = sprite_registry::get(item.spriteId);
                if (data.texture) {
                    SDL_FRect srcRect = {
                        0.0f, 0.0f,
                        static_cast<float>(data.frameWidth),
                        static_cast<float>(data.frameHeight)
                    };

                    float scale = std::min(
                        item.iconRect.w / data.frameWidth,
                        item.iconRect.h / data.frameHeight
                    );
                    float drawW = data.frameWidth * scale;
                    float drawH = data.frameHeight * scale;

                    SDL_FRect dstRect = {
                        item.iconRect.x + (item.iconRect.w - drawW) / 2.0f,
                        item.iconRect.y + (item.iconRect.h - drawH) / 2.0f,
                        drawW, drawH
                    };

                    SDL_RenderTexture(renderer, data.texture, &srcRect, &dstRect);
                }
            }

            float labelMaxWidth = item.slotRect.w - 8.0f;
            drawFittedDebugText(renderer, item.displayName,
                item.slotRect.x + item.slotRect.w / 2.0f,
                item.iconRect.y + item.iconRect.h + 8.0f,
                labelMaxWidth,
                SDL_Color{235, 235, 235, 255});
        }

        renderTabBar(renderer, mouseX, mouseY);

        // Drawn last so it renders on top of both the slot panel and the
        // tab bar - positioned in the gap directly above the slot panel.
        if (hovered) {
            renderTooltip(renderer, *hovered);
        }

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }

private:
    static bool inside(const SDL_FRect& r, float x, float y) {
        return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h;
    }

    static void drawFittedDebugText(SDL_Renderer* renderer, const std::string& text,
                                     float centerX, float topY, float maxWidth,
                                     SDL_Color color) {
        if (text.empty()) return;

        float rawWidth = static_cast<float>(text.size()) * 8.0f;
        float scale = std::min(1.0f, maxWidth / rawWidth);

        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);

        if (scale >= 0.999f) {
            SDL_RenderDebugText(renderer, centerX - rawWidth / 2.0f, topY, text.c_str());
            return;
        }

        SDL_SetRenderScale(renderer, scale, scale);
        float scaledWidth = rawWidth * scale;
        float drawX = (centerX - scaledWidth / 2.0f) / scale;
        float drawY = topY / scale;
        SDL_RenderDebugText(renderer, drawX, drawY, text.c_str());
        SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    }

    void renderTooltip(SDL_Renderer* renderer, const BuildMenuItem& item) const {
        const BuildingInfo* info = building_registry::getInfo(item.id);
        if (!info) return;

        std::string sizeStr = "Size: -";
        if (sprite_registry::has(item.spriteId)) {
            const SpriteData& data = sprite_registry::get(item.spriteId);
            sizeStr = "Size: " + std::to_string(static_cast<int>(data.footprintTiles.x)) +
                      "x" + std::to_string(static_cast<int>(data.footprintTiles.y));
        }
        std::string costStr = "Cost: " + formatCost(info->cost);

        float lineWidth1 = static_cast<float>(sizeStr.size()) * 8.0f;
        float lineWidth2 = static_cast<float>(costStr.size()) * 8.0f;
        float tooltipWidth = std::max(lineWidth1, lineWidth2) + 20.0f;
        float tooltipHeight = 44.0f;

        float centerX = item.slotRect.x + item.slotRect.w / 2.0f;

        // Sits directly above the slot panel (which starts at getSlotY()),
        // in the same space the tab bar occupies - drawn after the tab bar
        // so it layers on top of it.
        SDL_FRect tooltipRect = {
            centerX - tooltipWidth / 2.0f,
            getSlotY() - tooltipHeight - 10.0f,
            tooltipWidth,
            tooltipHeight
        };

        SDL_SetRenderDrawColor(renderer, 15, 15, 18, 235);
        SDL_RenderFillRect(renderer, &tooltipRect);
        SDL_SetRenderDrawColor(renderer, 140, 180, 255, 255);
        SDL_RenderRect(renderer, &tooltipRect);

        drawFittedDebugText(renderer, sizeStr, centerX, tooltipRect.y + 8.0f, tooltipWidth - 12.0f, SDL_Color{210, 210, 210, 255});
        drawFittedDebugText(renderer, costStr, centerX, tooltipRect.y + 24.0f, tooltipWidth - 12.0f, SDL_Color{210, 200, 140, 255});
    }

    std::vector<std::string> getGroups() const {
        std::set<std::string> unique;
        for (auto& [id, info] : building_registry::all()) {
            unique.insert(info.group);
        }

        std::vector<std::string> groups = { "All" };
        for (auto& g : unique) groups.push_back(g);
        return groups;
    }

    float getSlotY() const {
        return static_cast<float>(WINDOW_HEIGHT) - slotHeight;
    }

    float getTabY() const {
        return getSlotY() - tabHeight;
    }

    std::vector<BuildTab> layoutTabs() const {
        std::vector<BuildTab> tabs;
        auto groups = getGroups();

        int count = static_cast<int>(groups.size());
        float totalWidth = count * tabWidth;

        float startX = (WINDOW_WIDTH - totalWidth) / 2.0f;
        float tabY = getTabY();

        float x = startX;
        for (auto& label : groups) {
            SDL_FRect rect = { x, tabY, tabWidth, tabHeight };
            tabs.push_back(BuildTab{ label, rect });
            x += tabWidth;
        }
        return tabs;
    }

    void renderTabBar(SDL_Renderer* renderer, float mouseX, float mouseY) {
        auto tabs = layoutTabs();
        if (tabs.empty()) return;

        for (auto& tab : tabs) {
            bool isActive = (tab.label == activeGroup);
            bool isHovered = inside(tab.rect, mouseX, mouseY);

            SDL_Color bg = isActive ? SDL_Color{60, 90, 140, 255}
                          : isHovered ? SDL_Color{45, 48, 56, 255}
                          : SDL_Color{24, 25, 30, 255};

            SDL_SetRenderDrawColor(renderer, bg.r, bg.g, bg.b, bg.a);
            SDL_RenderFillRect(renderer, &tab.rect);

            SDL_SetRenderDrawColor(renderer, 90, 92, 100, 255);
            SDL_RenderRect(renderer, &tab.rect);

            drawFittedDebugText(renderer, tab.label,
                tab.rect.x + tab.rect.w / 2.0f,
                tab.rect.y + tab.rect.h / 2.0f - 5.0f,
                tab.rect.w - 12.0f,
                SDL_Color{235, 235, 235, 255});
        }
    }

    std::vector<BuildMenuItem> layoutMenuItems() const {
        std::vector<BuildMenuItem> items;

        std::vector<std::pair<std::string, const BuildingInfo*>> filtered;
        for (auto& [id, info] : building_registry::all()) {
            if (activeGroup != "All" && info.group != activeGroup) continue;
            filtered.push_back({ id, &info });
        }
        if (filtered.empty()) return items;

        int count = static_cast<int>(filtered.size());
        float totalWidth = count * slotWidth + (count - 1) * slotGap;
        float startX = (WINDOW_WIDTH - totalWidth) / 2.0f;
        float slotY = getSlotY();

        float x = startX;
        for (auto& [id, info] : filtered) {
            SDL_FRect slotRect = { x, slotY, slotWidth, slotHeight };
            SDL_FRect iconRect = {
                x + (slotWidth - iconSize) / 2.0f,
                slotY + 10.0f,
                iconSize,
                iconSize
            };
            items.push_back(BuildMenuItem{ id, info->entityId, info->displayName, slotRect, iconRect });
            x += slotWidth + slotGap;
        }
        return items;
    }

    std::string formatCost(const std::vector<ItemCost>& cost) const {
        std::ostringstream oss;
        for (size_t i = 0; i < cost.size(); ++i) {
            if (i > 0) oss << ", ";
            oss << cost[i].itemId << " x" << cost[i].amount;
        }
        return oss.str();
    }

    std::string activeGroup = "All";

    const float slotWidth    = 130.0f;
    const float slotHeight   = 160.0f;
    const float slotGap      = 14.0f;
    const float iconSize     = 96.0f;

    const float tabHeight = 40.0f;
    const float tabWidth  = 120.0f; // fixed width for every tab, regardless of label length
};