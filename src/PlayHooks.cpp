#include "Practice.hpp"
#include "Replay.hpp"
#include <chrono>
#include <ctime>
#include <cmath>
#include <deque>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <memory>
#include "AutoDeafen.hpp"
#include "RunStats.hpp"
#include "Config.hpp"
#include "HitboxSystem.hpp"
using namespace geode::prelude;
using namespace pulse;
namespace {
using Clock=std::chrono::steady_clock;
constexpr int jumpButton = 1;
std::deque<Clock::time_point> clicks;
void expireClicks(Clock::time_point now) {
    while(!clicks.empty() && now-clicks.front()>=std::chrono::seconds(1)) clicks.pop_front();
}
PlayLayer* guarded = nullptr;
StartPosObject* guardedStart = nullptr;
bool originalTestMode = false;

void releaseAttemptProtection(PlayLayer* play) {
    if (guarded != play) return;
    // A native StartPos change already set test mode for the new spawn.
    if (play->m_startPosObject == guardedStart) play->m_isTestMode = originalTestMode;
    guarded = nullptr;
    guardedStart = nullptr;
}
bool forwardingDeath=false;
bool invincible(PlayLayer* p,PlayerObject* player) {
    auto& c=Config::get();
    return p && player && c.noclip &&
        ((player==p->m_player1 && c.noclipP1) || (player==p->m_player2 && c.noclipP2));
}
void paintCheatDot(CCDrawNode* dot, bool assistedRun) {
    dot->clear();
    dot->m_bUseArea = false;
    constexpr ccColor4F outline{.10f, .12f, .15f, 1.f};
    auto color = assistedRun ? ccColor4F{.98f, .25f, .29f, 1.f} : ccColor4F{.25f, .88f, .39f, 1.f};
    dot->drawCircle({0, 0}, 4.f, color, .8f, outline, 48);
}
using CollisionIntervals = std::shared_ptr<std::vector<CollisionInterval> const>;

class CollisionIntervalsPopup final : public Popup {
    static constexpr size_t pageSize = 60;
    static constexpr float listWidth = 215.f;
    static constexpr float listHeight = 123.f;
    static constexpr float rowHeight = 17.f;

    CollisionIntervals intervals;
    bool platformer = false;
    size_t page = 0;
    ScrollLayer* list = nullptr;
    CCLabelBMFont* pageLabel = nullptr;
    CCMenuItemSpriteExtra* previous = nullptr;
    CCMenuItemSpriteExtra* next = nullptr;

    void updateList() {
        auto first = page * pageSize;
        auto last = std::min(first + pageSize, intervals->size());
        float contentHeight = std::max(listHeight, rowHeight * static_cast<float>(last - first));
        auto content = list->m_contentLayer;
        content->removeAllChildren();
        content->setContentSize({listWidth,contentHeight});
        for (auto index = first; index < last; ++index) {
            auto number = CCLabelBMFont::create(fmt::format("#{}",index + 1).c_str(),"goldFont.fnt");
            auto const& interval = (*intervals)[index];
            auto value = platformer ? fmt::format("{:.2f} s to {:.2f} s",interval.start,interval.end) :
                fmt::format("{:.2f}% to {:.2f}%",interval.start,interval.end);
            auto range = CCLabelBMFont::create(value.c_str(),"bigFont.fnt");
            auto y = contentHeight - rowHeight * (static_cast<float>(index - first) + .5f);
            number->setAnchorPoint({0.f,.5f});
            number->setScale(.37f);
            number->setPosition({22.f,y});
            range->setAnchorPoint({1.f,.5f});
            range->setScale(.39f);
            range->setPosition({listWidth - 22.f,y});
            content->addChild(number);
            content->addChild(range);
        }
        if (intervals->empty()) {
            auto empty = CCLabelBMFont::create("No deaths in this run","bigFont.fnt");
            empty->setScale(.44f);
            empty->setPosition({listWidth * .5f,listHeight * .5f});
            content->addChild(empty);
        }
        list->scrollToTop();
        auto hasPages = intervals->size() > pageSize;
        previous->setVisible(hasPages && page > 0);
        next->setVisible(hasPages && last < intervals->size());
        pageLabel->setVisible(hasPages);
        if (hasPages) pageLabel->setString(fmt::format("{}-{} / {}",first + 1,last,intervals->size()).c_str());
    }

public:
    static CollisionIntervalsPopup* create(CollisionIntervals const& data, bool platformer) {
        auto popup = new CollisionIntervalsPopup;
        if (!popup->init(245.f,192.f)) {
            delete popup;
            return nullptr;
        }
        popup->autorelease();
        popup->setTitle("Noclip death intervals");
        popup->intervals = data;
        popup->platformer = platformer;
        popup->list = ScrollLayer::create(CCSize{listWidth,listHeight});
        popup->list->setAnchorPoint({0.f,0.f});
        popup->list->setPosition({15.f,32.f});
        popup->m_mainLayer->addChild(popup->list,1);
        popup->pageLabel = CCLabelBMFont::create("","goldFont.fnt");
        popup->pageLabel->setScale(.38f);
        popup->m_mainLayer->addChildAtPosition(popup->pageLabel,Anchor::Bottom,{0.f,16.f});
        auto addPageButton = [popup](char const* text, int direction) {
            auto label = CCLabelBMFont::create(text,"goldFont.fnt");
            label->setScale(.44f);
            auto button = CCMenuItemExt::createSpriteExtra(label,[popup,direction](auto*) {
                if (direction < 0) --popup->page;
                else ++popup->page;
                popup->updateList();
            });
            popup->m_buttonMenu->addChildAtPosition(button,Anchor::Bottom,{direction * 85.f,16.f});
            return button;
        };
        popup->previous = addPageButton("<",-1);
        popup->next = addPageButton(">",1);
        popup->updateList();
        return popup;
    }
};

CCMenu* makeDeathHistoryButton(CCLabelBMFont* label, CollisionIntervals const& intervals, bool platformer) {
    auto button = CCMenuItemExt::createSpriteExtra(label,[intervals,platformer](auto*) {
        if (auto popup = CollisionIntervalsPopup::create(intervals,platformer)) popup->show();
    });
    auto menu = CCMenu::create();
    auto size = button->getContentSize();
    menu->setContentSize(size);
    menu->ignoreAnchorPointForPosition(false);
    menu->setAnchorPoint({.5f,.5f});
    button->setPosition({size.width * .5f,size.height * .5f});
    menu->addChild(button);
    return menu;
}

bool assistEnabled(Config const& c) {
    return (c.noclip && (c.noclipP1 || c.noclipP2)) || c.speed != 100 ||
        c.live || (c.hitboxTrail && !c.death) || c.layoutMode;
}
void protectSession(PlayLayer* play) {
    if (!play) return;
    if (guarded != play || guardedStart != play->m_startPosObject) {
        guarded = play;
        guardedStart = play->m_startPosObject;
        originalTestMode = play->m_isTestMode;
    }
    play->m_isTestMode = true;
}

void assisted(PlayLayer* play) {
    auto const& c = Config::get();
    if (c.manualSafe || (c.autoSafe && assistEnabled(c))) protectSession(play);
}

bool jumpHeld(PlayerObject* player) {
    auto jump = player->m_holdingButtons.find(jumpButton);
    return jump != player->m_holdingButtons.end() && jump->second;
}

void recordTrailCollision(PlayLayer* play, PlayerObject* player);
void recordTrailPress(PlayLayer* play, PlayerObject* player);
void refreshPlayHud(PlayLayer* play, float dt);
}

class $modify(PulseClock,GJBaseGameLayer) {
    int checkCollisions(PlayerObject* player, float dt, bool ignoreDamage) {
        if (Config::get().hitboxTrail) {
            if (auto play = PlayLayer::get(); static_cast<GJBaseGameLayer*>(play) == this)
                recordTrailCollision(play,player);
        }
        return GJBaseGameLayer::checkCollisions(player,dt,ignoreDamage);
    }
    void handleButton(bool down,int button,bool first) {
        auto& replay=Replay::get();
        if(static_cast<GJBaseGameLayer*>(PlayLayer::get())==this) {
            if(replay.active==Replay::Play && replay.block && !replay.dispatching) return;
            if(replay.active==Replay::Record && replay.events.size()<1000000)
                replay.events.push_back({replay.time,button,down,first});
        }
        if (auto play = PlayLayer::get(); down && button == jumpButton && static_cast<GJBaseGameLayer*>(play) == this) {
            auto now = Clock::now();
            expireClicks(now);
            clicks.push_back(now);
        }
        GJBaseGameLayer::handleButton(down,button,first);
    }
    void update(float dt) {
        auto play=PlayLayer::get();
        if (play && static_cast<GJBaseGameLayer*>(play) == this) assisted(play);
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
        if (play && static_cast<GJBaseGameLayer*>(play) == this && PlayLayer::get() == play) {
            refreshPlayHud(play,dt);
        }
    }
};
class $modify(PulseSave,GJGameLevel) {
    void savePercentage(int percent,bool practice,int clicks,int attempts,bool valid) {
        if (guarded && guarded->m_level==this) return;
        GJGameLevel::savePercentage(percent,practice,clicks,attempts,valid);
    }
};
class $modify(PulseCompletionSave, GameStatsManager) {
    void completedLevel(GJGameLevel* level) {
        if (guarded && guarded->m_level == level) return;
        GameStatsManager::completedLevel(level);
    }
};
class $modify(PulsePlayer,PlayerObject) {
    bool pushButton(PlayerButton button) {
        auto const& c = Config::get();
        if (static_cast<int>(button) == jumpButton && c.hitboxTrail && c.trailPresses &&
            !m_inputsLocked && !m_isLocked && !m_controlsDisabled && !jumpHeld(this)) {
            if (auto play = PlayLayer::get()) recordTrailPress(play,this);
        }
        return PlayerObject::pushButton(button);
    }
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
        PracticeState practice;
        AutoDeafen audio;
        CCDrawNode* marks = nullptr;
        CCDrawNode* deathHitboxes = nullptr;
        CCLayerColor* tint = nullptr;
        CCDrawNode* indicator = nullptr;
        std::optional<bool> indicatorState;
        Clock::time_point tintUntil{};
        struct TrailSample {
            CCRect outer, inner;
            unsigned progressTick;
            bool held;
            std::optional<CCRect> press;
        };
        std::array<std::deque<TrailSample>, 2> trail;
        std::array<std::optional<CCRect>, 2> pendingPress;
        bool resetting = false, loadedCheckpoint = false;
        bool ranWithAssist = false, syncedByPulse = false;
        CCDrawNode* liveHitboxes = nullptr;
        bool deathSnapshot = false, drewContacts = false;
        unsigned attempt=0;
        std::array<CCLabelBMFont*,Count> labels{};
        Clock::time_point entered=Clock::now(), attemptStart=entered, lastHudFrame{};
        unsigned hudFrame = 0;
        HudNumber progressDisplay, accuracyDisplay, bestDisplay, frameSeconds;
        float runStart = 0, bestStart = 0, bestEnd = 0;
        float displayedBestStart = 0;
        double fps = 0.;
        float remaining=0, controlsClock=1;
        bool finished=false, usedNoclip=false;
    };
    CCDrawNode* drawing(CCDrawNode*& slot) {
        if (!slot) {
            auto parent = m_debugDrawNode ? m_debugDrawNode->getParent() : nullptr;
            if (!parent) parent = m_objectLayer;
            if (!parent) return nullptr;
            slot = CCDrawNode::create();
            slot->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
            slot->m_bUseArea = false;
            parent->addChild(slot, 9999);
        }
        return slot;
    }
    void drawLevelHitboxes(CCDrawNode* node, GameObject* focused = nullptr) {
        forEachObjectInView(*this,[&](GameObject* object) {
            if (object == focused || object == m_anticheatSpike || object == m_player1 ||
                object == m_player2 || !object->m_isActivated || object->m_isGroupDisabled) return;
            auto type = object->m_objectType;
            if (type == GameObjectType::Decoration || type == GameObjectType::CollisionObject) return;
            if (type == GameObjectType::Modifier && object->m_objectID != 1334 &&
                (object->m_objectID < 200 || object->m_objectID > 203)) return;
            drawObjectHitbox(node,object);
        });
    }
    void addObject(GameObject* object) {
        PlayLayer::addObject(object);
        m_fields->practice.addObject(object);
    }
    void setupHasCompleted() {
        m_fields->practice.finishLoading(this);
        PlayLayer::setupHasCompleted();
        if (m_uiLayer) m_fields->practice.refreshControls(this, m_uiLayer);
    }
    static bool chooseStart(PlayLayer* play, int direction) {
        if (!play) return false;
        auto& practice = static_cast<PulsePlay*>(play)->m_fields->practice;
        if (!practice.switchTo(play, direction)) return false;
        if (play->m_uiLayer) practice.refreshControls(play, play->m_uiLayer);
        return true;
    }
    bool playerDied() {
        return (m_player1 && m_player1->m_isDead) ||
            (m_gameState.m_isDualMode && m_player2 && m_player2->m_isDead);
    }
    bool canRecordTrail(PlayerObject* player) {
        return player && !player->m_isDead && !m_isPaused && !m_levelEndAnimationStarted &&
            !m_fields->resetting && !m_fields->finished &&
            (player == m_player1 || (player == m_player2 && m_gameState.m_isDualMode));
    }
    static void recordPress(PlayLayer* play, PlayerObject* player) {
        auto hook = static_cast<PulsePlay*>(play);
        if (!hook->canRecordTrail(player) || !play->m_started) return;
        // Preserve the hitbox before the native press can change position or velocity.
        hook->m_fields->pendingPress[player == play->m_player1 ? 0 : 1] = player->getObjectRect();
    }
    static void recordCollision(PlayLayer* play, PlayerObject* player) {
        auto hook = static_cast<PulsePlay*>(play);
        if (!hook->canRecordTrail(player)) return;
        auto& f = *hook->m_fields.self();

        size_t index = player == play->m_player1 ? 0 : 1;
        auto& samples = f.trail[index];
        auto const outer = player->getObjectRect();
        auto const inner = player->getObjectRect(.3f,.3f);
        auto const tick = play->m_gameState.m_currentProgress;
        // Collision checks use the position after this player's movement step.
        auto held = jumpHeld(player);
        auto press = std::exchange(f.pendingPress[index],std::nullopt);
        if (!samples.empty() && samples.back().progressTick == tick &&
            outer.equals(samples.back().outer) && inner.equals(samples.back().inner)) {
            samples.back().held = held;
            if (press) samples.back().press = press;
            return;
        }
        samples.push_back({outer,inner,tick,held,press});
        while (samples.size() > static_cast<size_t>(Config::get().trailLength)) samples.pop_front();
    }
    void drawTrail(CCDrawNode* node) {
        auto const length = Config::get().trailLength;
        for (auto const& samples : m_fields->trail) {
            auto size = static_cast<int>(samples.size());
            auto first = std::max(0, size - length);
            for (int i = first; i < size; ++i) {
                auto const& sample = samples[i];
                bool highlight = sample.held && Config::get().trailClicks;
                auto outer = overlayColor(highlight ? TrailClick : PlayerOuter);
                auto inner = overlayColor(highlight ? TrailClick : PlayerInner);
                auto fade = highlight ? 1.f : .12f + .48f * (i - first + 1) / (size - first);
                outer.a *= fade;
                inner.a *= fade;
                drawHitboxRect(node,sample.outer,outer,highlight ? .16f : 0.f);
                drawHitboxRect(node,sample.inner,inner,0.f);
            }
        }
        if (!Config::get().trailPresses) return;

        auto color = overlayColor(TrailPress);
        for (auto const& samples : m_fields->trail) {
            auto first = std::max(0, static_cast<int>(samples.size()) - length);
            for (auto i = static_cast<size_t>(first); i < samples.size(); ++i) {
                auto const& press = samples[i].press;
                if (!press) continue;
                drawHitboxRect(node,*press,color,0.f);
            }
        }
    }
    void drawDeathSnapshot(CCDrawNode* node, PlayerObject* player, GameObject* obstacle) {
        auto const& c = Config::get();
        if (!c.deathObjectOnly) {
            drawLevelHitboxes(node, obstacle);
            if (c.hitboxTrail) drawTrail(node);
            if (m_gameState.m_isDualMode) {
                drawPlayerHitbox(node, player == m_player1 ? m_player2 : m_player1);
            }
        }
        if (obstacle != m_anticheatSpike) drawObjectHitbox(node, obstacle, true);
        drawPlayerHitbox(node, player);
    }
    void destroyPlayer(PlayerObject* player, GameObject* obstacle) {
        auto const& c = Config::get();
        auto& f = *m_fields.self();
        bool prevent = invincible(this, player) && (!obstacle || obstacle != m_anticheatSpike);
        if (prevent) {
            if (f.resetting || f.finished) return;
            assisted(this);
            f.usedNoclip = f.ranWithAssist = true;
            auto contact = RunStats::Contact{reinterpret_cast<uintptr_t>(player), reinterpret_cast<uintptr_t>(obstacle)};
            bool firstContact = !f.stats.current.contains(contact);
            auto location = m_isPlatformer ? m_timePlayed : preciseProgress();
            bool newDeath = f.stats.hit(contact, location);
            if (newDeath && c.noclipTint) {
                f.tintUntil = Clock::now() + std::chrono::milliseconds(c.tintTime);
                refreshTint();
            }
            bool showSnapshot = c.death && c.deathOnNoclip;
            if (showSnapshot ? newDeath : c.contact && firstContact) {
                if (auto node = drawing(f.marks)) {
                    if (showSnapshot) {
                        node->clear();
                        drawDeathSnapshot(node,player,obstacle);
                    } else {
                        if (!f.drewContacts) node->clear();
                        drawObjectHitbox(node, obstacle, true);
                        drawPlayerHitbox(node, player);
                    }
                    node->setVisible(true);
                    f.drewContacts = true;
                    f.remaining = c.duration / 1000.f;
                }
            }
            return;
        }

        CCDrawNode* snapshot = nullptr;
        auto attempt = f.attempt;
        if (c.death && !f.resetting && !f.deathSnapshot && !playerDied() && player) {
            snapshot = drawing(f.deathHitboxes);
            if (snapshot) {
                snapshot->setVisible(false);
                snapshot->clear();
                drawDeathSnapshot(snapshot,player,obstacle);
            }
        }
        bool wasDead = playerDied();
        f.audio.end();
        auto wasForwarding = std::exchange(forwardingDeath, true);
        PlayLayer::destroyPlayer(player, obstacle);
        forwardingDeath = wasForwarding;

        constexpr int respawnActionTag = 0x10;
        if (c.respawnDelayMs >= 0 && f.attempt == attempt && !wasDead && playerDied()) {
            if (auto original = getActionByTag(respawnActionTag)) {
                auto replacement = CCSequence::create(CCDelayTime::create(c.respawnDelayMs / 1000.f),
                    CCCallFunc::create(this,callfunc_selector(PlayLayer::delayedResetLevel)),nullptr);
                replacement->setTag(respawnActionTag);
                stopAction(original);
                runAction(replacement);
            }
        }

        if (snapshot && f.attempt == attempt && playerDied()) {
            f.deathSnapshot = true;
            if (f.marks) f.marks->setVisible(false);
            if (f.liveHitboxes) f.liveHitboxes->setVisible(false);
            snapshot->setVisible(true);
        }
    }
    void refreshPracticeMusic(bool restartSong) {
        auto& f = *m_fields.self();
        if (!m_isPracticeMode) return;
        auto const enabled = Config::get().practiceMusic;
        if (enabled == m_practiceMusicSync || (!enabled && !f.syncedByPulse)) return;
        m_practiceMusicSync = enabled;
        f.syncedByPulse = enabled;
        if (restartSong) startMusic();
    }
    static void refreshMusic(PlayLayer* play) {
        if (play) static_cast<PulsePlay*>(play)->refreshPracticeMusic(true);
    }
    void togglePracticeMode(bool practice) {
        PlayLayer::togglePracticeMode(practice);
        refreshPracticeMusic(true);
    }
    void storeCheckpoint(CheckpointObject* checkpoint) {
        constexpr unsigned nativeLimit = 50;
        if (!m_isPracticeMode || !Config::get().unlimitedCheckpoints || !checkpoint ||
            !m_checkpointArray || m_checkpointArray->count() < nativeLimit) {
            return PlayLayer::storeCheckpoint(checkpoint);
        }

        // Keep the native checkpoint and marker together without evicting the oldest one.
        m_checkpointArray->addObject(checkpoint);
        if (auto marker = checkpoint->m_physicalCheckpointObject) addToSection(marker);
    }
    void loadFromCheckpoint(CheckpointObject* checkpoint) {
        if (checkpoint) m_fields->loadedCheckpoint = true;
        PlayLayer::loadFromCheckpoint(checkpoint);
    }
    void refreshTint() {
        auto& f = *m_fields.self();
        auto const& c = Config::get();
        if (!m_uiLayer || !c.noclipTint || !c.noclip || f.resetting || f.finished || playerDied() || Clock::now() >= f.tintUntil) {
            if (f.tint) f.tint->setVisible(false);
            return;
        }
        auto color = rgba(c.colors[NoclipTint]);
        if (!f.tint) {
            f.tint = CCLayerColor::create(color);
            m_uiLayer->addChild(f.tint, 490);
        }
        auto director = CCDirector::get();
        auto origin = director->getVisibleOrigin();
        auto size = director->getVisibleSize();
        auto low = m_uiLayer->convertToNodeSpace(origin);
        auto high = m_uiLayer->convertToNodeSpace({origin.x + size.width, origin.y + size.height});
        f.tint->setPosition(low);
        f.tint->setContentSize({high.x - low.x, high.y - low.y});
        f.tint->setColor({color.r, color.g, color.b});
        f.tint->setOpacity(static_cast<GLubyte>(c.tintOpacity * 255 / 100));
        f.tint->setVisible(true);
    }
    void updateAttemptAssist() {
        auto& f = *m_fields.self();
        f.ranWithAssist |= assistEnabled(Config::get()) || Replay::get().active == Replay::Play;
    }
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto& f=*m_fields.self();
        auto& c=Config::get();
        assisted(this);
        const bool alive = m_player1 && !playerDied() && !f.resetting && !m_levelEndAnimationStarted;
        if (alive && !f.finished) {
            updateAttemptAssist();
            if (c.noclip) f.usedNoclip = true;
            if (f.usedNoclip) f.stats.finishSample(c.noclip ? dt : 0.f);
            if (!m_isPlatformer) f.audio.progress(getCurrentPercent());
        }
        if (!c.hitboxTrail) {
            for (auto& samples : f.trail) samples.clear();
            f.pendingPress = {};
        } else if (alive && !m_gameState.m_isDualMode) {
            f.trail[1].clear();
            f.pendingPress[1].reset();
        }
        if (!f.drewContacts && f.remaining > 0 && (f.remaining -= dt) <= 0) {
            if (f.marks) f.marks->setVisible(false);
        }
        f.drewContacts = false;
        const bool liveTrail = c.hitboxTrail && (c.live || !c.death);
        if (alive && (c.live || liveTrail)) {
            if (auto node = drawing(f.liveHitboxes)) {
                node->clear();
                node->setVisible(true);
                if (liveTrail) drawTrail(node);
                if (c.live) {
                    drawLevelHitboxes(node);
                    drawPlayerHitbox(node, m_player1);
                    if (m_gameState.m_isDualMode) drawPlayerHitbox(node, m_player2);
                }
            }
        } else if (f.liveHitboxes) {
            f.liveHitboxes->setVisible(false);
        }
        refreshTint();
        if (alive && !m_isPlatformer) trackRun(static_cast<float>(preciseProgress()));
    }
    static void refreshHud(PlayLayer* play, float dt) {
        static_cast<PulsePlay*>(play)->updateHud(dt);
    }
    void updateHud(float dt) {
        auto& f = *m_fields.self();
        auto const& c = Config::get();
        if (!m_uiLayer || f.resetting) return;

        f.controlsClock += dt;
        if (f.controlsClock >= .1f) {
            f.practice.refreshControls(this,m_uiLayer);
            f.controlsClock = 0;
        }

        auto director = CCDirector::get();
        auto now = Clock::now();
        auto frame = director->getTotalFrames();
        auto frameCount = frame - f.hudFrame;
        double elapsed = f.lastHudFrame == Clock::time_point{} ? 0. :
            std::chrono::duration<double>(now - f.lastHudFrame).count();
        if (f.lastHudFrame != Clock::time_point{} && frameCount == 0) return;
        f.lastHudFrame = now;
        f.hudFrame = frame;
        if (elapsed > .20) {
            f.frameSeconds.reset();
        } else if (elapsed > 0. && frameCount > 0) {
            f.fps = 1. / f.frameSeconds.update(elapsed / frameCount,elapsed,.35);
        }

        if (c.cheatIndicator) {
            if (!f.indicator) {
                f.indicator = CCDrawNode::create();
                m_uiLayer->addChild(f.indicator, 501);
            }
            auto origin = director->getVisibleOrigin();
            auto size = director->getVisibleSize();
            f.indicator->setPosition(m_uiLayer->convertToNodeSpace({origin.x + size.width - 10.f, origin.y + 10.f}));
            bool assistedRun = f.ranWithAssist;
            if (f.indicatorState != assistedRun) {
                paintCheatDot(f.indicator, assistedRun);
                f.indicatorState = assistedRun;
            }
            f.indicator->setVisible(true);
        } else if (f.indicator) {
            f.indicator->setVisible(false);
        }
        expireClicks(now);
        if (!c.noclip) f.accuracyDisplay.reset();
        if (f.displayedBestStart != f.bestStart) {
            f.bestDisplay.reset();
            f.displayedBestStart = f.bestStart;
        }
        bool running = !f.finished && !playerDied();
        double exactProgress = m_isPlatformer ? 0. : preciseProgress();
        double exactAccuracy = c.noclip ? f.stats.accuracy() : 100.;
        double percent = running ? f.progressDisplay.update(exactProgress,elapsed) : exactProgress;
        double accuracy = running && c.noclip ? f.accuracyDisplay.update(exactAccuracy,elapsed) : exactAccuracy;
        double best = running ? f.bestDisplay.update(f.bestEnd,elapsed) : f.bestEnd;
        std::array<int,6> rows{};
        auto size=director->getWinSize();
        float scale=.30f*c.hudScale/100.f;
        for(int i=0;i<Count;++i) {
            if (!availableMetric(i)) continue;
            auto& label=f.labels[i];
            bool visible = c.hud && (c.visible & (1 << i)) &&
                ((i != Deaths && i != Accuracy) || c.noclip);
            if(!visible) { if(label) label->setVisible(false); continue; }
            if(!label) {
                label=CCLabelBMFont::create("","bigFont.fnt");
                m_uiLayer->addChild(label,500);
            }
            std::string value;
            switch(i) {
                case Attempt:value=fmt::format("Try {}",std::max(1u,f.attempt));break;
                case Deaths:value=fmt::format("Deaths {}",f.stats.deaths);break;
                case Accuracy:value=fmt::format("{:.2f}% accuracy",accuracy);break;
                case Progress:value=m_isPlatformer?"Progress --":fmt::format("{:.2f}%",percent);break;
                case Fps:value=fmt::format("{:.0f} FPS",f.fps);break;
                case Cps:value=fmt::format("{} CPS",clicks.size());break;
                case Jumps:value=fmt::format("Jumps {}",m_jumps);break;
                case ReplayState: {
                    auto mode = Replay::get().active;
                    value = mode == Replay::Record ? "Replay recording" :
                        mode == Replay::Play ? "Replay playing" : "Replay idle";
                    break;
                }
                case AttemptTime:value=fmt::format("Try {:.2f}s",std::chrono::duration<double>(now-f.attemptStart).count());break;
                case SessionTime:value=fmt::format("Session {:.2f}s",std::chrono::duration<double>(now-f.entered).count());break;
                case LocalClock: {
                    auto localNow = std::time(nullptr);
                    std::tm local{};
                    if (localtime_s(&local, &localNow) == 0) {
                        value = fmt::format("{}:{:02}:{:02} {}", (local.tm_hour + 11) % 12 + 1,
                            local.tm_min, local.tm_sec, local.tm_hour < 12 ? "AM" : "PM");
                    }
                    break;
                }
                case Best:
                    value = m_isPlatformer ? "Best run --" :
                        fmt::format("Best run {:.2f}% - {:.2f}%", f.bestStart, best);
                    break;
            }
            int slot=c.anchor[i];
            float ax=(slot%3)*.5f, ay=slot<3?1.f:0.f;
            float margin=6+rows[slot]++*36*scale;
            if (value != label->getString()) label->setString(value.c_str());
            label->setScale(scale);
            label->setAnchorPoint({ax,ay}); label->setOpacity(c.hudOpacity*255/100);
            label->setPosition({6+(size.width-12)*ax,ay?size.height-margin:margin});
            label->setVisible(true);
        }
    }
    void trackRun(float percent) {
        auto& f = *m_fields.self();
        if (percent - f.runStart > f.bestEnd - f.bestStart) {
            f.bestStart = f.runStart;
            f.bestEnd = percent;
        }
    }
    double preciseProgress() {
        return std::clamp(static_cast<double>(getCurrentPercent()), 0., 100.);
    }
    void updateProgressbar() {
        PlayLayer::updateProgressbar();
        auto const& c = Config::get();
        if (!c.accuratePercentage || m_isPlatformer || !m_percentageLabel) return;
        auto scale = std::pow(10., c.percentageDecimals);
        auto percent = m_hasCompletedLevel ? 100. : std::min(preciseProgress(), 100. - 1. / scale);
        if (c.percentageDecimals == 0) percent = std::floor(percent);
        auto text = fmt::format("{:.{}f}%", percent, c.percentageDecimals);
        m_percentageLabel->setString(text.c_str());
    }
    void resetLevel() {
        auto& f=*m_fields.self();
        f.resetting = true;
        f.loadedCheckpoint = false;
        Replay::get().reset();
        clicks.clear();
        f.attemptStart = Clock::now();
        f.controlsClock = 1;
        f.progressDisplay.reset();
        f.accuracyDisplay.reset();
        f.bestDisplay.reset();
        ++f.attempt;
        f.audio.reset();
        f.stats = {};
        f.finished = f.usedNoclip = f.ranWithAssist = false;
        releaseAttemptProtection(this);
        updateAttemptAssist();
        f.remaining = 0;
        f.tintUntil = {};
        f.deathSnapshot = f.drewContacts = false;
        f.pendingPress = {};
        for (auto& samples : f.trail) samples.clear();
        for (auto node : {f.marks, f.liveHitboxes, f.deathHitboxes}) {
            if (!node) continue;
            node->setVisible(false);
            node->clear();
        }
        if (f.tint) f.tint->setVisible(false);
        assisted(this);
        if (Replay::get().active == Replay::Play) protectSession(this);
        refreshPracticeMusic(false);
        auto start = m_startPosObject;
        auto settings = start ? start->m_startSettings : nullptr;
        if (settings && Config::get().smartStart && !m_isPlatformer) {
            StartState original(*settings);
            f.practice.infer(this, start).apply(*settings);
            PlayLayer::resetLevel();
            original.apply(*settings);
        } else {
            PlayLayer::resetLevel();
        }
        f.runStart = !m_isPlatformer && (m_startPosObject || f.loadedCheckpoint) ?
            static_cast<float>(preciseProgress()) : 0.f;
        f.resetting = false;
        refreshPracticeMusic(true);
    }
    void levelComplete() {
        auto& f = *m_fields.self();
        if (f.finished) return;
        f.finished = true;
        if (!m_isPlatformer) trackRun(100.f);
        refreshTint();
        f.audio.end();
        updateAttemptAssist();
        Replay::get().stop();
        assisted(this);
        if (Config::get().cleanPractice && m_isPracticeMode && !m_startPosObject &&
            !f.loadedCheckpoint && !f.ranWithAssist && !m_isTestMode) {
            m_isPracticeMode = false;
        }
        PlayLayer::levelComplete();
    }
    static void addEndStats(PlayLayer* play, CCNode* panel) {
        if (!play || !panel) return;
        auto const& f = *static_cast<PulsePlay*>(play)->m_fields.self();
        auto const& c = Config::get();
        auto size = CCDirector::get()->getWinSize();
        if (c.cheatIndicator) {
            auto dot = CCDrawNode::create();
            dot->setID("pulse-cheat-indicator");
            CCPoint position{size.width * .5f - 150.f, size.height * .5f + 91.f};
            auto background = panel->getChildByID("background");
            if (!background) background = panel->getChildByType<CCScale9Sprite>(0);
            if (background) {
                auto bounds = background->boundingBox();
                position = CCPoint{bounds.getMinX() + 15.f, bounds.getMaxY() - 15.f};
            }
            dot->setPosition(position);
            paintCheatDot(dot, f.ranWithAssist);
            panel->addChild(dot, 10);
        }
        if (!f.usedNoclip) return;

        auto deaths = CCLabelBMFont::create(fmt::format("Deaths: {}", f.stats.deaths).c_str(), "goldFont.fnt");
        auto accuracy = CCLabelBMFont::create(
            fmt::format("Accuracy: {:.2f}%", f.stats.accuracy()).c_str(), "goldFont.fnt");
        auto summary = panel->getChildByID("summary-container");
        if (!summary || !summary->getLayout()) {
            std::vector<Ref<CCLabelBMFont>> labels;
            for (auto child : CCArrayExt<CCNode*>(panel->getChildren())) {
                auto label = typeinfo_cast<CCLabelBMFont*>(child);
                if (!label) continue;
                std::string_view text = label->getString();
                if (text.starts_with("Attempts") || text.starts_with("Jumps") ||
                    text.starts_with("Time") || text.starts_with("Points")) labels.emplace_back(label);
            }
            std::ranges::sort(labels, {}, [](auto const& label) { return label->getPositionY(); });
            summary = CCNode::create();
            summary->setAnchorPoint({.5f,.5f});
            summary->setContentSize({230.f, 80.f});
            summary->setPosition({size.width * .5f, size.height * .5f + 9.f});
            auto layout = ColumnLayout::create();
            layout->setGap(2.f);
            layout->setAutoScale(true);
            layout->setDefaultScaleLimits(.24f, .6f);
            summary->setLayout(layout);
            panel->addChild(summary, 10);
            for (auto& label : labels) {
                label->removeFromParentAndCleanup(false);
                summary->addChild(label);
            }
        }
        auto intervals = std::make_shared<std::vector<CollisionInterval> const>(f.stats.collisionIntervals);
        auto deathsMenu = makeDeathHistoryButton(deaths,intervals,play->m_isPlatformer);
        auto accuracyMenu = makeDeathHistoryButton(accuracy,intervals,play->m_isPlatformer);
        deathsMenu->setID("pulse-noclip-deaths");
        accuracyMenu->setID("pulse-noclip-accuracy");
        // The native summary layout runs bottom to top.
        summary->addChild(accuracyMenu, -2);
        summary->addChild(deathsMenu, -1);
        summary->sortAllChildren();
        summary->updateLayout();
    }
    void onQuit() {
        m_fields->audio.end();
        PlayLayer::onQuit();
    }
    void onExit() {
        m_fields->audio.end();
        clicks.clear(); Replay::get().stop();
        PlayLayer::onExit();
        releaseAttemptProtection(this);
    }
};

namespace {
void recordTrailCollision(PlayLayer* play, PlayerObject* player) {
    PulsePlay::recordCollision(play, player);
}
void recordTrailPress(PlayLayer* play, PlayerObject* player) {
    PulsePlay::recordPress(play,player);
}
void refreshPlayHud(PlayLayer* play, float dt) {
    PulsePlay::refreshHud(play,dt);
}
}

bool pulse::switchStart(PlayLayer* play, int direction) {
    return PulsePlay::chooseStart(play, direction);
}

void pulse::refreshPracticeMusic(PlayLayer* play) {
    PulsePlay::refreshMusic(play);
}

class $modify(PulseEndStats, EndLevelLayer) {
    void customSetup() {
        EndLevelLayer::customSetup();
        PulsePlay::addEndStats(m_playLayer, m_mainLayer);
    }
};
