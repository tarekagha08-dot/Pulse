#pragma once
#include <Geode/Geode.hpp>
#include <array>
#include <cstdint>

namespace pulse {
enum OverlayColor { Hazard, Solid, Passable, Special, PlayerOuter, PlayerInner, PlayerRotated, NoclipTint, Wave, TrailClick, TrailPress, OverlayColorCount };

inline constexpr std::array<std::uint32_t, OverlayColorCount> defaultColors{
    0xff3d52ff, 0x4787ffff, 0x52d6ffff, 0x4fed94ff, 0xffd14aff,
    0x4fed94ff, 0xffebb5d9, 0xff334030, 0x5ae0d7ff, 0xf064e9ff, 0x70f9ffff
};

inline cocos2d::ccColor4B rgba(std::uint32_t color) {
    return {static_cast<GLubyte>(color >> 24), static_cast<GLubyte>(color >> 16),
            static_cast<GLubyte>(color >> 8), static_cast<GLubyte>(color)};
}
}
