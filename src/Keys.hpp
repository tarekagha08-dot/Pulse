#pragma once
#include "Config.hpp"
namespace pulse {
struct Shortcut { char const* name; bool Config::* setting; };
inline constexpr Shortcut shortcuts[]={
    {"Noclip",&Config::noclip},{"Show labels",&Config::hud},{"Hitboxes",&Config::live},
    {"Collision outlines",&Config::contact},{"Auto-deafen",&Config::audio},{"Safe mode",&Config::manualSafe},
    {"No shake",&Config::quietShake},{"Hide death effect",&Config::quietDeath},{"Hide spider dash",&Config::quietSpider}
};
inline bool hasBinding(int key) {
    auto& c=Config::get();
    return key!=0 && std::find(c.bindings.begin(),c.bindings.end(),key)!=c.bindings.end();
}
}
