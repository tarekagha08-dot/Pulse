#pragma once
#include <Geode/Geode.hpp>
namespace pulse {
inline void outline(cocos2d::CCDrawNode* node,GameObject* object,cocos2d::ccColor4F color) {
    if (!object || !node) return;
    auto r=object->getObjectRect();
    cocos2d::CCPoint corners[]={{r.getMinX(),r.getMinY()},{r.getMaxX(),r.getMinY()},
        {r.getMaxX(),r.getMaxY()},{r.getMinX(),r.getMaxY()}};
    node->drawPolygon(corners,4,{color.r,color.g,color.b,.09f},.85f,color);
}
}
