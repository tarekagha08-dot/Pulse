#pragma once
#include <Geode/Geode.hpp>
#include <algorithm>
#include "HudLayout.hpp"
namespace pulse {
struct Config {
    bool noclip=false, contact=true, death=false, live=false, hud=false, audio=false, restore=true;
    int threshold=70, duration=350, key=0, speed=100;
    int visible=15, hudScale=100, hudOpacity=90;
    std::array<int,Count> anchor{};
    bool quietShake=false,quietDeath=false,quietSpawn=false,quietSpider=false;
    int captureMode=0;
    int theme=0,uiScale=85,animMs=250,altKey=0;
    bool autoFocus=false,manualSafe=false;
    bool disableEditorKeys=true,confirmRestart=false,confirmFull=false,confirmPractice=false,confirmNormal=false,confirmExit=false;
    std::array<int,9> bindings{};
    bool startSwitcher=true,startArrows=true,startNoPractice=false,smartStart=false;
    bool smartMode=true,smartSpeed=true,smartSize=true,smartMirror=true,noclipP1=true,noclipP2=true;
    int startScale=100;
    static Config& get() {
        static Config c = [] {
            Config v;
            auto m=geode::Mod::get();
#define LOAD(field) v.field=m->getSavedValue<decltype(v.field)>(#field,v.field)
            LOAD(noclip); LOAD(contact); LOAD(death); LOAD(live); LOAD(hud); LOAD(audio); LOAD(restore);
            LOAD(threshold); LOAD(duration); LOAD(key); LOAD(speed);
            LOAD(visible); LOAD(hudScale); LOAD(hudOpacity);
            LOAD(quietShake); LOAD(quietDeath); LOAD(quietSpawn); LOAD(quietSpider);
            for(int i=0;i<Count;++i)
                v.anchor[i]=std::clamp(m->getSavedValue<int>("hud-anchor-"+std::to_string(i),0),0,5);
            v.hudScale=std::clamp(v.hudScale,60,140);
            v.hudOpacity=std::clamp(v.hudOpacity,25,100);
        LOAD(captureMode); LOAD(theme); LOAD(uiScale); LOAD(animMs); LOAD(altKey); LOAD(autoFocus); LOAD(manualSafe);
        LOAD(disableEditorKeys); LOAD(confirmRestart); LOAD(confirmFull); LOAD(confirmPractice); LOAD(confirmNormal); LOAD(confirmExit);
        LOAD(startSwitcher); LOAD(startArrows); LOAD(startNoPractice); LOAD(smartStart); LOAD(smartMode); LOAD(smartSpeed); LOAD(smartSize); LOAD(smartMirror); LOAD(noclipP1); LOAD(noclipP2); LOAD(startScale);
#undef LOAD
            v.threshold=std::clamp(v.threshold,1,100);
            v.duration=std::clamp(v.duration,200,500);
            v.speed=std::clamp(v.speed,25,200);
            v.key=std::clamp(v.key,0,3);
            v.captureMode=std::clamp(v.captureMode,0,2);
            v.uiScale=std::clamp(v.uiScale,50,140); v.animMs=std::clamp(v.animMs,0,700); v.theme=std::clamp(v.theme,0,2);
            for(size_t i=0;i<v.bindings.size();++i)
                v.bindings[i]=m->getSavedValue<int>("shortcut-"+std::to_string(i),0);
            v.startScale=std::clamp(v.startScale,50,160);
            return v;
        }();
        return c;
    }
    void save() const {
        auto m=geode::Mod::get();
#define SAVE(field) m->setSavedValue(#field,field)
        SAVE(noclip); SAVE(contact); SAVE(death); SAVE(live); SAVE(hud); SAVE(audio); SAVE(restore);
        SAVE(threshold); SAVE(duration); SAVE(key); SAVE(speed);
        SAVE(visible); SAVE(hudScale); SAVE(hudOpacity);
        SAVE(quietShake); SAVE(quietDeath); SAVE(quietSpawn); SAVE(quietSpider);
        for(int i=0;i<Count;++i) m->setSavedValue("hud-anchor-"+std::to_string(i),anchor[i]);
        SAVE(captureMode); SAVE(theme); SAVE(uiScale); SAVE(animMs); SAVE(altKey); SAVE(autoFocus); SAVE(manualSafe);
        SAVE(disableEditorKeys); SAVE(confirmRestart); SAVE(confirmFull); SAVE(confirmPractice); SAVE(confirmNormal); SAVE(confirmExit);
        for(size_t i=0;i<bindings.size();++i) m->setSavedValue("shortcut-"+std::to_string(i),bindings[i]);
        SAVE(startSwitcher); SAVE(startArrows); SAVE(startNoPractice); SAVE(smartStart); SAVE(smartMode); SAVE(smartSpeed); SAVE(smartSize); SAVE(smartMirror); SAVE(noclipP1); SAVE(noclipP2); SAVE(startScale);
#undef SAVE
    }
};
}
