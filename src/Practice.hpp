#pragma once
#include <Geode/Geode.hpp>
#include <vector>

namespace pulse {
void protectSession(PlayLayer*);
bool switchStart(PlayLayer*, int direction);
void refreshPracticeMusic(PlayLayer*);
void refreshFpsOverride();

// Temporarily apply Smart StartPos settings during the native reset.
struct StartState {
    int mode;
    Speed speed;
    bool mini, dual, mirror, flipped;
    explicit StartState(LevelSettingsObject const& settings);
    void apply(LevelSettingsObject& settings) const;
};

class PracticeState {
public:
    void addObject(GameObject* object);
    void finishLoading();
    bool switchTo(PlayLayer* play, int direction);
    StartState infer(PlayLayer* play, StartPosObject* start) const;
    void refreshControls(PlayLayer* play, cocos2d::CCNode* parent) const;

private:
    struct Portal {
        float x;
        int id;
    };
    bool canSwitch(PlayLayer* play) const;
    int selectedIndex(PlayLayer* play) const;

    std::vector<geode::Ref<StartPosObject>> m_positions;
    std::vector<Portal> m_portals;
    int m_selected = -1; // Follow the native selection until the first manual switch.
    bool m_loaded = false;
};
}
