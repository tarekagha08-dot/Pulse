#pragma once
#include <Geode/Geode.hpp>
#include <algorithm>
namespace pulse {
struct Config {
    bool noclip=false, contact=true, death=false, live=false, hud=true, audio=false, restore=true;
    int threshold=70, duration=350, key=0, speed=100;
    static Config& get() {
        static Config c = [] {
            Config v;
            auto m=geode::Mod::get();
#define LOAD(field) v.field=m->getSavedValue<decltype(v.field)>(#field,v.field)
            LOAD(noclip); LOAD(contact); LOAD(death); LOAD(live); LOAD(hud); LOAD(audio); LOAD(restore);
            LOAD(threshold); LOAD(duration); LOAD(key); LOAD(speed);
#undef LOAD
            v.threshold=std::clamp(v.threshold,1,100);
            v.duration=std::clamp(v.duration,200,500);
            v.speed=std::clamp(v.speed,25,200);
            v.key=std::clamp(v.key,0,3);
            return v;
        }();
        return c;
    }
    void save() const {
        auto m=geode::Mod::get();
#define SAVE(field) m->setSavedValue(#field,field)
        SAVE(noclip); SAVE(contact); SAVE(death); SAVE(live); SAVE(hud); SAVE(audio); SAVE(restore);
        SAVE(threshold); SAVE(duration); SAVE(key); SAVE(speed);
#undef SAVE
    }
};
}
