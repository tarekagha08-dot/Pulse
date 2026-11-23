#include "Practice.hpp"
#include "Replay.hpp"
#include <chrono>
#include <deque>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include "AutoDeafen.hpp"
#include "RunStats.hpp"
#include "Config.hpp"
#include "HitboxSystem.hpp"
using namespace geode::prelude;
using namespace pulse;
namespace {
using Clock=std::chrono::steady_clock;
std::deque<Clock::time_point> clicks;
void expireClicks(Clock::time_point now) {
    while(!clicks.empty() && now-clicks.front()>=std::chrono::seconds(1)) clicks.pop_front();
}
PlayLayer* guarded=nullptr;
bool forwardingDeath=false;
bool invincible(PlayLayer* p,PlayerObject* player) {
    auto& c=Config::get();
    return p && player && c.noclip &&
        ((player==p->m_player1 && c.noclipP1) || (player==p->m_player2 && c.noclipP2));
}
bool assisted(PlayLayer* p) {
    auto& c=Config::get();
    if (p && (c.manualSafe || c.noclip || c.speed!=100)) guarded=p;
    if (p && guarded==p) p->m_isTestMode=true;
    return p && guarded==p;
}
}
// Scale only the active gameplay layer's simulation delta.
void pulse::protectSession(PlayLayer* p) { if(p) { guarded=p; p->m_isTestMode=true; } }
class $modify(PulseClock,GJBaseGameLayer) {
    void handleButton(bool down,int button,bool first) {
        auto& replay=Replay::get();
        if(static_cast<GJBaseGameLayer*>(PlayLayer::get())==this) {
            if(replay.active==Replay::Play && replay.block && !replay.dispatching) return;
            if(replay.active==Replay::Record && replay.events.size()<1000000)
                replay.events.push_back({replay.time,button,down,first});
        }
        if(down && button==1 && static_cast<GJBaseGameLayer*>(PlayLayer::get())==this) {
            auto now=Clock::now(); expireClicks(now); clicks.push_back(now);
        }
        GJBaseGameLayer::handleButton(down,button,first);
    }
    void update(float dt) {
        auto play=PlayLayer::get();
        if (static_cast<GJBaseGameLayer*>(play)==this && assisted(play)) dt*=Config::get().speed/100.f;
        auto& replay=Replay::get();
        if(play && static_cast<GJBaseGameLayer*>(play)==this && replay.active!=Replay::Idle) {
            if(replay.active==Replay::Play) {
                protectSession(play);
                replay.dispatching=true;
                while(replay.cursor<replay.events.size() && replay.events[replay.cursor].t<=replay.time) {
                    auto event=replay.events[replay.cursor++];
                    handleButton(event.down,event.button,event.first);
                }
                replay.dispatching=false;
            }
            replay.time+=dt;
        }
        GJBaseGameLayer::update(dt);
    }
};
class $modify(PulseSave,GJGameLevel) {
    void savePercentage(int percent,bool practice,int clicks,int attempts,bool valid) {
        if (guarded && guarded->m_level==this) return;
        GJGameLevel::savePercentage(percent,practice,clicks,attempts,valid);
    }
};
class $modify(PulsePlayerDeath,PlayerObject) {
    void playerDestroyed(bool noEffects) {
        auto play=PlayLayer::get();
        if(!forwardingDeath && invincible(play,this)) {
            play->destroyPlayer(this,nullptr);
            return;
        }
        PlayerObject::playerDestroyed(noEffects);
    }
};
class $modify(PulsePlay,PlayLayer) {
    struct Fields {
        RunStats stats;
        AutoDeafen audio;
        CCDrawNode* marks=nullptr;
        bool enabledDebug=false, drewContacts=false;
        unsigned attempt=0;
        std::array<CCLabelBMFont*,Count> labels{};
        Clock::time_point entered=Clock::now(), attemptStart=entered, sampleTime=entered;
        unsigned baseFrame=0, sampleFrame=0;
        bool timing=false;
        float fps=0,best=0;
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
    void addObject(GameObject* object) {
        PlayLayer::addObject(object);
        collectStartPos(this,object);
    }
    void destroyPlayer(PlayerObject* player,GameObject* obstacle) {
        auto& c=Config::get();
        auto& f=*m_fields.self();
        bool prevent=invincible(this,player) && (!obstacle || obstacle!=m_anticheatSpike);
        bool firstCallback=!prevent;
        if (prevent) {
            assisted(this);
            f.usedNoclip=true;
            firstCallback=!f.stats.current.contains({reinterpret_cast<uintptr_t>(player),reinterpret_cast<uintptr_t>(obstacle)});
            f.stats.hit({reinterpret_cast<uintptr_t>(player),reinterpret_cast<uintptr_t>(obstacle)},getCurrentPercent());
        }
        if ((prevent && c.contact && firstCallback) || (!prevent && c.death)) {
            auto node=drawing(f.marks);
            if(node) {
                // Each snapshot owns its geometry, independent of obstacle lifetime.
                if(!prevent || !f.drewContacts) node->clear();
                f.drewContacts=prevent;
                outline(node,player,{.2f,.9f,1,1});
                outline(node,obstacle,{1,.35f,.28f,1});
                f.remaining=c.duration/1000.f;
            }
        }
        if(prevent) return;
        f.audio.end();
        auto wasForwarding=std::exchange(forwardingDeath,true);
        PlayLayer::destroyPlayer(player,obstacle);
        forwardingDeath=wasForwarding;
    }
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto& f=*m_fields.self();
        auto& c=Config::get();
        bool guard=assisted(this);
        if (!f.finished && m_player1 && !m_player1->m_isDead) {
            if(c.noclip) { f.usedNoclip=true; f.stats.finishSample(dt); }
            if(!m_isPlatformer) f.audio.progress(getCurrentPercent());
        }
        if(!f.drewContacts && f.remaining>0 && (f.remaining-=dt)<=0 && f.marks) f.marks->clear();
        f.drewContacts=false;
        if(c.live && !m_isDebugDrawEnabled) {
            toggleDebugDraw();
            f.enabledDebug=m_isDebugDrawEnabled;
        } else if(!c.live && f.enabledDebug) {
            if(m_isDebugDrawEnabled) toggleDebugDraw();
            f.enabledDebug=false;
        }
        auto now=Clock::now();
        auto director=CCDirector::get();
        unsigned frame=director->getTotalFrames();
        if(!f.timing) { f.baseFrame=f.sampleFrame=frame; f.timing=true; }
        double elapsed=std::chrono::duration<double>(now-f.sampleTime).count();
        if(elapsed>=.5) {
            f.fps=(frame-f.sampleFrame)/elapsed; f.sampleFrame=frame; f.sampleTime=now;
        }
        float percent=m_isPlatformer?0.f:getCurrentPercent();
        f.best=std::max(f.best,percent);
        f.hudClock+=dt;
        if(!m_uiLayer || f.hudClock<.1f) return;
        refreshStartControls(this,m_uiLayer);
        f.hudClock=0;
        expireClicks(now);
        std::array<int,6> rows{};
        auto size=director->getWinSize();
        float scale=.30f*c.hudScale/100.f;
        for(int i=0;i<Count;++i) {
            auto& label=f.labels[i];
            bool visible=c.hud && (c.visible&(1<<i)) && (i!=Assisted || guard);
            if(!visible) { if(label) label->setVisible(false); continue; }
            if(!label) {
                label=CCLabelBMFont::create("","bigFont.fnt");
                m_uiLayer->addChild(label,500);
            }
            std::string value;
            switch(i) {
                case Attempt:value=fmt::format("Try {}",std::max(1u,f.attempt));break;
                case Deaths:value=fmt::format("Deaths {}",f.stats.deaths);break;
                case Accuracy:value=fmt::format("{:.1f}% clean",f.stats.accuracy());break;
                case Assisted:value="ASSISTED";break;
                case Progress:value=m_isPlatformer?"Progress --":fmt::format("{:.1f}%",percent);break;
                case Fps:value=fmt::format("{:.0f} FPS",f.fps);break;
                case Cps:value=fmt::format("{} CPS",clicks.size());break;
                case AttemptTime:value=fmt::format("Try {:.1f}s",std::chrono::duration<double>(now-f.attemptStart).count());break;
                case SessionTime:value=fmt::format("Session {:.0f}s",std::chrono::duration<double>(now-f.entered).count());break;
                case Position:value=m_player1?fmt::format("X {:.0f}  Y {:.0f}",m_player1->getPositionX(),m_player1->getPositionY()):"Position --";break;
                case Frames:value=fmt::format("Frame {}",frame-f.baseFrame);break;
                case Best:value=m_isPlatformer?"Best --":fmt::format("Best {:.1f}%",f.best);break;
            }
            int slot=c.anchor[i];
            float ax=(slot%3)*.5f, ay=slot<3?1.f:0.f;
            float margin=6+rows[slot]++*36*scale;
            label->setString(value.c_str()); label->setScale(scale);
            label->setAnchorPoint({ax,ay}); label->setOpacity(c.hudOpacity*255/100);
            label->setPosition({6+(size.width-12)*ax,ay?size.height-margin:margin});
            label->setVisible(true);
        }
    }
    void resetLevel() {
        auto& f=*m_fields.self();
        Replay::get().reset();
        clicks.clear(); f.attemptStart=Clock::now(); f.hudClock=1;
        ++f.attempt; f.audio.reset(); f.stats={}; f.finished=false; f.usedNoclip=false; f.remaining=0;
        if(f.marks) f.marks->clear();
        assisted(this);
        auto start=m_startPosObject;
        auto settings=start?start->m_startSettings:nullptr;
        if(settings && Config::get().smartStart) {
            StartState original(*settings);
            inferStart(this,start).apply(*settings);
            protectSession(this);
            PlayLayer::resetLevel();
            original.apply(*settings);
        } else {
            PlayLayer::resetLevel();
        }
    }
    void levelComplete() {
        auto& f=*m_fields.self();
        f.audio.end();
        Replay::get().stop();
        if(!assisted(this)) { PlayLayer::levelComplete(); return; }
        if(f.finished) return;
        f.finished=true;
        std::string info="Assisted session. Progress withheld.";
        if(f.usedNoclip) {
            info+=fmt::format("\n\n<cc>{} prevented deaths</c>\n{:.2f}% clean time",f.stats.deaths,f.stats.accuracy());
            if(f.stats.deaths) info+=fmt::format("\nFirst {:.1f}%    Last {:.1f}%",f.stats.first,f.stats.last);
        }
        geode::createQuickPopup("Pulse  /  Run results",info,"Exit","Retry",
            [this](auto*,bool retry){ if(PlayLayer::get()!=this) return; if(retry) resetLevel(); else onQuit(); });
    }
    void onQuit() { m_fields->audio.end(); PlayLayer::onQuit(); }
    void onExit() {
        m_fields->audio.end();
        clicks.clear(); Replay::get().stop();
        clearStartPositions(this);
        PlayLayer::onExit();
        if(guarded==this) guarded=nullptr;
    }
};
