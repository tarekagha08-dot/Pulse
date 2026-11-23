#include "Practice.hpp"
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include "AutoDeafen.hpp"
#include "RunStats.hpp"
#include "Config.hpp"
#include "HitboxSystem.hpp"
using namespace geode::prelude;
using namespace pulse;
namespace {
PlayLayer* guarded=nullptr;
bool assisted(PlayLayer* p) {
    auto& c=Config::get();
    if (p && (c.noclip || c.speed!=100)) guarded=p;
    if (p && guarded==p) p->m_isTestMode=true;
    return p && guarded==p;
}
}
// Scale only the active gameplay layer's simulation delta.
void pulse::protectSession(PlayLayer* p) { if(p) { guarded=p; p->m_isTestMode=true; } }
class $modify(PulseClock,GJBaseGameLayer) {
    void update(float dt) {
        auto play=PlayLayer::get();
        if (static_cast<GJBaseGameLayer*>(play)==this && assisted(play)) dt*=Config::get().speed/100.f;
        GJBaseGameLayer::update(dt);
    }
};
class $modify(PulseSave,GJGameLevel) {
    void savePercentage(int percent,bool practice,int clicks,int attempts,bool valid) {
        if (guarded && guarded->m_level==this) return;
        GJGameLevel::savePercentage(percent,practice,clicks,attempts,valid);
    }
};
class $modify(PulsePlay,PlayLayer) {
    struct Fields {
        RunStats stats;
        AutoDeafen audio;
        CCDrawNode* marks=nullptr;
        bool enabledDebug=false;
        unsigned attempt=0;
        CCLabelBMFont* label=nullptr;
        float remaining=0, hudClock=1;
        bool finished=false, usedNoclip=false;
    };
    CCDrawNode* drawing(CCDrawNode*& slot) {
        if (!slot && m_objectLayer) {
            slot=CCDrawNode::create();
            m_objectLayer->addChild(slot,9999);
        }
        return slot;
    }
    void destroyPlayer(PlayerObject* player,GameObject* obstacle) {
        auto& c=Config::get();
        auto& f=*m_fields.self();
        bool prevent=player && obstacle && obstacle!=m_anticheatSpike && c.noclip && !player->m_isDead;
        if (prevent) {
            assisted(this);
            f.usedNoclip=true;
            f.stats.hit({reinterpret_cast<uintptr_t>(player),reinterpret_cast<uintptr_t>(obstacle)},getCurrentPercent());
        }
        if ((prevent && c.contact) || (!prevent && c.death)) {
            auto node=drawing(f.marks);
            if(node) {
                // Each snapshot owns its geometry, independent of obstacle lifetime.
                node->clear();
                outline(node,player,{.2f,.9f,1,1});
                outline(node,obstacle,{1,.35f,.28f,1});
                f.remaining=c.duration/1000.f;
            }
        }
        if(prevent) return;
        f.audio.end();
        PlayLayer::destroyPlayer(player,obstacle);
    }
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto& f=*m_fields.self();
        auto& c=Config::get();
        bool guard=assisted(this);
        if (!f.finished && m_player1 && !m_player1->m_isDead) {
            if(c.noclip) { f.usedNoclip=true; f.stats.finishSample(); }
            if(!m_isPlatformer) f.audio.progress(getCurrentPercent());
        }
        if(f.remaining>0 && (f.remaining-=dt)<=0 && f.marks) f.marks->clear();
        if(c.live && !m_isDebugDrawEnabled) {
            toggleDebugDraw();
            f.enabledDebug=m_isDebugDrawEnabled;
        } else if(!c.live && f.enabledDebug) {
            if(m_isDebugDrawEnabled) toggleDebugDraw();
            f.enabledDebug=false;
        }
        if(!f.label && m_uiLayer) {
            f.label=CCLabelBMFont::create("","bigFont.fnt");
            f.label->setAnchorPoint({0,1}); f.label->setScale(.30f);
            f.label->setPosition({7,CCDirector::get()->getWinSize().height-8});
            m_uiLayer->addChild(f.label,500);
        }
        f.hudClock+=dt;
        if(f.label && f.hudClock>=.1f) {
            f.hudClock=0;
            std::string line=guard ? "ASSISTED   " : "";
            if(c.hud) line+=fmt::format("Try {}   {} deaths   {:.1f}% clean",std::max(1u,f.attempt),f.stats.deaths,f.stats.accuracy());
            f.label->setString(line.c_str());
        }
    }
    void resetLevel() {
        auto& f=*m_fields.self();
        ++f.attempt; f.audio.reset(); f.stats={}; f.finished=false; f.usedNoclip=false; f.remaining=0;
        if(f.marks) f.marks->clear();
        assisted(this);
        PlayLayer::resetLevel();
    }
    void levelComplete() {
        auto& f=*m_fields.self();
        f.audio.end();
        if(!assisted(this)) { PlayLayer::levelComplete(); return; }
        if(f.finished) return;
        f.finished=true;
        std::string info="Assisted session. Progress withheld.";
        if(f.usedNoclip) {
            info+=fmt::format("\n\n<cc>{} prevented deaths</c>\n{:.2f}% clean updates",f.stats.deaths,f.stats.accuracy());
            if(f.stats.deaths) info+=fmt::format("\nFirst {:.1f}%    Last {:.1f}%",f.stats.first,f.stats.last);
        }
        geode::createQuickPopup("Pulse  /  Run results",info,"Exit","Retry",
            [this](auto*,bool retry){ if(PlayLayer::get()!=this) return; if(retry) resetLevel(); else onQuit(); });
    }
    void onQuit() { m_fields->audio.end(); PlayLayer::onQuit(); }
    void onExit() {
        m_fields->audio.end();
        PlayLayer::onExit();
        if(guarded==this) guarded=nullptr;
    }
};
