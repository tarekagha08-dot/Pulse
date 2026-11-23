#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include "Config.hpp"
using pulse::Config;
class $modify(PulseCamera,GJBaseGameLayer) {
    void shakeCamera(float duration,float strength,float interval) {
        if(static_cast<GJBaseGameLayer*>(PlayLayer::get())!=this || !Config::get().quietShake)
            GJBaseGameLayer::shakeCamera(duration,strength,interval);
    }
};
class $modify(PulseEffects,PlayerObject) {
    bool activePlayer() {
        auto p=PlayLayer::get();
        return p && (p->m_player1==this || p->m_player2==this);
    }
    void playDeathEffect() {
        if(!Config::get().quietDeath || !activePlayer()) PlayerObject::playDeathEffect();
    }
    void playSpawnEffect() {
        if(!Config::get().quietSpawn || !activePlayer()) PlayerObject::playSpawnEffect();
    }
    void playSpiderDashEffect(cocos2d::CCPoint a,cocos2d::CCPoint b) {
        if(!Config::get().quietSpider || !activePlayer()) PlayerObject::playSpiderDashEffect(a,b);
    }
};
