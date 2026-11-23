#pragma once
#include <Geode/Geode.hpp>
#include <vector>
namespace pulse {
void protectSession(PlayLayer*);
bool canSwitchStart(PlayLayer*);
bool switchStart(PlayLayer*,int direction);

// Snapshot the native StartPos fields so inference never modifies the level data.
struct StartState {
    int mode;
    Speed speed;
    bool mini,dual,mirror,flipped;
    explicit StartState(LevelSettingsObject const& s);
    void apply(LevelSettingsObject& s) const;
};
StartState inferStart(PlayLayer*,StartPosObject*);
void collectStartPos(PlayLayer*,GameObject*);
void clearStartPositions(PlayLayer*);
void refreshStartControls(PlayLayer*,cocos2d::CCNode*);
}
