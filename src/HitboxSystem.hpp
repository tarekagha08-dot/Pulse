#pragma once
#include <Geode/Geode.hpp>
#include <utility>
#include "Config.hpp"

namespace pulse {
using cocos2d::CCDrawNode;
using cocos2d::CCPoint;
using cocos2d::CCRect;
using cocos2d::ccColor4F;

template <class Function>
void forEachObjectInView(GJBaseGameLayer& layer, Function&& function) {
    auto const columns = static_cast<int>(std::min(layer.m_sections.size(), layer.m_sectionSizes.size()));
    for (int x = std::max(0,layer.m_leftSectionIndex); x < columns && x <= layer.m_rightSectionIndex; ++x) {
        auto column = layer.m_sections[x];
        auto sizes = layer.m_sectionSizes[x];
        if (!column || !sizes) continue;
        auto const rows = static_cast<int>(std::min(column->size(),sizes->size()));
        for (int y = std::max(0,layer.m_bottomSectionIndex); y < rows && y <= layer.m_topSectionIndex; ++y) {
            auto section = (*column)[y];
            if (!section) continue;
            int count = std::min((*sizes)[y],static_cast<int>(section->size()));
            for (int i = 0; i < count; ++i) {
                if (auto object = (*section)[i]) function(object);
            }
        }
    }
}

inline ccColor4F overlayColor(OverlayColor slot) {
    auto color = rgba(Config::get().colors[slot]);
    return {color.r / 255.f, color.g / 255.f, color.b / 255.f, color.a / 255.f};
}

inline constexpr float strokeWidth = .42f;

inline ccColor4F hitboxFill(ccColor4F color, float alpha = .09f) {
    color.a *= alpha;
    return color;
}

inline void drawHitboxRect(CCDrawNode* node, CCRect const& bounds, ccColor4F stroke, float alpha = .09f) {
    if (bounds.size.width <= 0.f || bounds.size.height <= 0.f) return;
    CCPoint corners[] = {{bounds.getMinX(), bounds.getMinY()}, {bounds.getMaxX(), bounds.getMinY()},
                         {bounds.getMaxX(), bounds.getMaxY()}, {bounds.getMinX(), bounds.getMaxY()}};
    node->drawPolygon(corners, 4, hitboxFill(stroke, alpha), strokeWidth, stroke);
}

inline void drawPlayerHitbox(CCDrawNode* node, PlayerObject* player) {
    if (!player) return;
    if (auto box = player->m_orientedBox) {
        auto stroke = overlayColor(PlayerRotated);
        node->drawPolygon(box->m_corners.data(), 4, hitboxFill(stroke, 0.f), strokeWidth, stroke);
    }
    drawHitboxRect(node, player->getObjectRect(), overlayColor(PlayerOuter));
    drawHitboxRect(node, player->getObjectRect(.3f, .3f), overlayColor(PlayerInner), 0.f);
}

inline void drawObjectHitbox(CCDrawNode* node, GameObject* object, bool contact = false) {
    if (!object) return;
    auto type = object->m_objectType;
    bool hazard = type == GameObjectType::Hazard || type == GameObjectType::AnimatedHazard;
    bool solid = type == GameObjectType::Solid || type == GameObjectType::Slope;
    auto stroke = contact || hazard ? overlayColor(Hazard) : overlayColor(Special);
    if (!contact && solid) stroke = object->m_isPassable ? overlayColor(Passable) : overlayColor(Solid);

    if (float radius = hazard ? object->getObjectRadius() : 0.f; radius > 0.f) {
        node->drawCircle(object->getPosition(), radius, hitboxFill(stroke), strokeWidth, stroke, 24);
        return;
    }
    if (!solid && object->m_orientedBox) {
        node->drawPolygon(object->m_orientedBox->m_corners.data(), 4, hitboxFill(stroke), strokeWidth, stroke);
        return;
    }

    bool rectDirty = object->m_isObjectRectDirty;
    bool offsetCalculated = object->m_boxOffsetCalculated;
    auto bounds = object->getObjectRect();
    object->m_isObjectRectDirty = rectDirty;
    object->m_boxOffsetCalculated = offsetCalculated;
    if (type == GameObjectType::Slope) {
        CCPoint corners[] = {{bounds.getMinX(), bounds.getMinY()}, {bounds.getMaxX(), bounds.getMinY()},
                             {bounds.getMinX(), bounds.getMaxY()}};
        CCPoint topRight{bounds.getMaxX(), bounds.getMaxY()};
        switch (object->m_slopeDirection) {
            case 0: case 7: corners[2] = topRight; break;
            case 1: case 5: corners[0] = topRight; std::swap(corners[1], corners[2]); break;
            case 3: case 6: corners[1] = topRight; break;
        }
        node->drawPolygon(corners, 3, hitboxFill(stroke), strokeWidth, stroke);
    } else {
        drawHitboxRect(node, bounds, stroke);
    }
}
}
