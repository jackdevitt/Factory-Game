#pragma once

#include "renderable.h"
#include "animator.h"
#include "events/event_registry.h"
#include "events/subscriber_event.h"
#include "assets/sprite/sprite_registry.h"
#include "math/coordinate.h"
#include "assets/sprite/collision_type.h"
#include <vector>
#include <string>

class entity {
public:

    renderable* sprite;
    animator* anim = nullptr;
    std::vector<std::string> subscriptions;

    float tileX = 0.0f;
    float tileY = 0.0f;

    SDL_FPoint leftCorner  = {0.0f, 0.0f};
    SDL_FPoint rightCorner = {0.0f, 0.0f};
    SDL_FPoint centerPoint;

    SDL_FPoint footprintTiles = {1.0f, 1.0f};
    SDL_FRect collisionBoxTiles = {0.0f, 0.0f, 0.0f, 0.0f};
    CollisionType collision = CollisionType::None;

    SDL_FPoint hitboxScalar = {1.0f, 1.0f};
    SDL_FPoint hitboxTransform = {0.0f, 0.0f};

    std::string id = "";

    entity(const std::string& spriteKey, coordinate tile) {
        tileX = tile.x;
        tileY = tile.y;

        id = spriteKey;
        const SpriteData& data = sprite_registry::get(spriteKey);
    
        footprintTiles = data.footprintTiles;
        collisionBoxTiles = data.collisionBoxTiles;
        collision = data.collision;
        hitboxScalar = data.hitboxScalar;
        hitboxTransform = data.hitboxTransform;

        sprite = new renderable(sprite_registry::getRenderer(), data.texture, data.drawOffsetPx, data.frameWidth, data.frameHeight, data.drawHeight);

        calculateDepth();
    }

    entity(const std::string& spriteKey, float x, float y) {
        tileX = x / TILE_WIDTH;
        tileY = y / TILE_HEIGHT;

        id = spriteKey;
        const SpriteData& data = sprite_registry::get(spriteKey);
    
        footprintTiles = data.footprintTiles;
        collisionBoxTiles = data.collisionBoxTiles;
        collision = data.collision;
        hitboxScalar = data.hitboxScalar;
        hitboxTransform = data.hitboxTransform;

        sprite = new renderable(sprite_registry::getRenderer(), data.texture, data.drawOffsetPx, data.frameWidth, data.frameHeight, data.drawHeight);

        calculateDepth();
    }

    virtual ~entity() {
        for (const auto& eventId : subscriptions) {
            auto e = event_registry::get<subscriber_event>(eventId);
            if (e) {
                e -> unsubscribe(this);
            }
        }
        delete sprite;
        delete anim;
    }

    void setAnimator(animator* a) {
        anim = a;
        anim->sprite = sprite;
        anim->setAction(anim->defaultAction);
    }

    virtual void update(float deltaTime) {
        if (anim) anim->animate(deltaTime);
    }

    virtual void draw(float camX, float camY) {
        sprite->draw(tileX, tileY, camX, camY);
    }

    void calculateDepth() {
        float fw = footprintTiles.x * hitboxScalar.x;
        float fh = footprintTiles.y * hitboxScalar.y;
        float ox = tileX + hitboxTransform.x;
        float oy = tileY + hitboxTransform.y;

        float leftX  = ox - fw;
        float leftY  = oy;
        float rightX = ox;
        float rightY = oy - fh;

        float centerX = (leftX + rightX) / 2.0f;
        float centerY = (leftY + rightY) / 2.0f;

        this->leftCorner  = {leftX,  leftY };
        this->rightCorner = {rightX, rightY};
        this->centerPoint = {centerX, centerY};
    }

    void subscribe(const std::string& eventId) {
        auto e = event_registry::get<subscriber_event>(eventId);
        if (e) {
            e->subscribe(this);
            subscriptions.push_back(eventId);
        }
    }
};