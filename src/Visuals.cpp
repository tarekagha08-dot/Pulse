#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/CCActionInterval.hpp>
#include <Geode/binding/RewardUnlockLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/CameraTriggerGameObject.hpp>
#include <Geode/modify/EffectGameObject.hpp>
#include <Geode/modify/GhostTrailEffect.hpp>
#include <Geode/modify/GJEffectManager.hpp>
#include <Geode/modify/RingObject.hpp>
#include <Geode/modify/ShaderLayer.hpp>
#include <Geode/binding/PlayerFireBoostSprite.hpp>
#include "HitboxSystem.hpp"
using namespace geode::prelude;
using pulse::Config;
namespace {
bool isPlaying(GJBaseGameLayer* layer) {
    return layer && static_cast<GJBaseGameLayer*>(PlayLayer::get()) == layer;
}

class HiddenEffects {
    std::vector<Ref<CCNode>> nodes;
public:
    void hide(CCNode* node) {
        if (!node || !node->isVisible()) return;
        nodes.emplace_back(node);
        node->setVisible(false);
    }
    void hideParticles(CCArray* array) {
        if (!array) return;
        for (auto particle : CCArrayExt<CCParticleSystemQuad*>(array)) {
            hide(particle);
            hide(particle->getBatchNode());
        }
    }
    void hideParticleCollections(CCDictionary* dictionary) {
        if (!dictionary) return;
        for (auto const& [name, array] : CCDictionaryExt<std::string_view,CCArray*>(dictionary)) {
            hideParticles(array);
        }
    }
    void hidePlayerEffects(PlayerObject* player, Config const& c) {
        if (!player) return;
        if (c.hidePlayer) {
            hide(player);
            hide(player->m_robotBatchNode);
            hide(player->m_spiderBatchNode);
        }
        if (c.hidePlayer || c.noGhostTrail) hide(player->m_ghostTrail);
        if (c.hidePlayer || c.noTrail) {
            hide(player->m_regularTrail);
            hide(player->m_shipStreak);
        }
        if (c.hidePlayer) hide(player->m_waveTrail);
        if (c.noGlow) {
            hide(player->m_iconGlow);
            hide(player->m_vehicleGlow);
        }
        if (c.hidePlayer || c.noShipFire) {
            if (auto fire = player->m_shipClickParticles) {
                hide(fire);
                hide(fire->getBatchNode());
            }
        }
        if (c.hidePlayer || c.noRobotFire) {
            hide(player->m_robotFire);
            hide(player->m_robotBurstParticles);
        }
        if (c.hidePlayer || c.noSwingFire) {
            hide(player->m_swingFireMiddle);
            hide(player->m_swingFireBottom);
            hide(player->m_swingFireTop);
            hide(player->m_swingBurstParticles1);
            hide(player->m_swingBurstParticles2);
        }
        if (c.hidePlayer || c.noParticles) hideParticles(player->m_particleSystems);
    }
    ~HiddenEffects() {
        for (auto& node : nodes) node->setVisible(true);
    }
};

bool blockCameraTrigger(int objectID) {
    auto const& c = Config::get();
    switch (objectID) {
        case 1913: return c.noCamera || c.noCameraZoom; // Zoom
        case 1914: // Static
        case 1916: // Offset
        case 2015: // Rotate
        case 2016: // Guide
        case 2062: // Edge
        case 2925: // Mode
            return c.noCamera;
        default: return false;
    }
}
}

class $modify(PulseCamera,GJBaseGameLayer) {
    void shakeCamera(float duration,float strength,float interval) {
        if (!isPlaying(this) || !Config::get().quietShake)
            GJBaseGameLayer::shakeCamera(duration,strength,interval);
    }
    void updateZoom(float zoom, float duration, int easing, float rate, int uniqueID, int controlID) {
        auto const& c = Config::get();
        if (isPlaying(this) && (c.noCamera || c.noCameraZoom)) zoom = 1.f;
        GJBaseGameLayer::updateZoom(zoom,duration,easing,rate,uniqueID,controlID);
    }
    void toggleFlipped(bool flipped, bool noEffects) {
        GJBaseGameLayer::toggleFlipped(flipped && !(isPlaying(this) && Config::get().noMirror),noEffects);
    }
    void lightningFlash(CCPoint from, CCPoint to, ccColor3B color, float width, float duration,
                        int displacement, bool flash, float opacity) {
        if (isPlaying(this) && Config::get().noPortalLightning) return;
        GJBaseGameLayer::lightningFlash(from,to,color,width,duration,displacement,flash,opacity);
    }
    void visit() override {
        if (!isPlaying(this)) return GJBaseGameLayer::visit();
        auto const& c = Config::get();
        HiddenEffects hidden;
        hidden.hidePlayerEffects(m_player1,c);
        hidden.hidePlayerEffects(m_player2,c);
        if (c.layoutMode) {
            pulse::forEachObjectInView(*this,[&](GameObject* object) {
                if (object != m_player1 && object != m_player2 && object->m_objectType == GameObjectType::Decoration) {
                    hidden.hide(object);
                }
            });
        }
        if (c.noGlow || c.layoutMode) {
            for (auto glow : {m_glowLayerT4,m_glowLayerT3,m_glowLayerT2,m_glowLayerT1,
                 m_glowLayerB1,m_glowLayerB2,m_glowLayerB3,m_glowLayerB4,m_glowLayerB5}) {
                hidden.hide(glow);
            }
        }
        if (c.noParticles || c.layoutMode) {
            hidden.hide(m_glitterParticles);
            hidden.hideParticles(m_unclaimedParticles);
            hidden.hideParticleCollections(m_particlesDict);
            hidden.hideParticleCollections(m_claimedParticles);
            hidden.hideParticleCollections(m_customParticles);
        }
        GJBaseGameLayer::visit();
    }
};
class $modify(PulseCameraTriggers,CameraTriggerGameObject) {
    void triggerObject(GJBaseGameLayer* layer, int uniqueID, std::vector<int> const* remapKeys) override {
        if (!isPlaying(layer) || !blockCameraTrigger(m_objectID))
            CameraTriggerGameObject::triggerObject(layer,uniqueID,remapKeys);
    }
};
class $modify(PulseEffectTriggers,EffectGameObject) {
    void triggerObject(GJBaseGameLayer* layer, int uniqueID, std::vector<int> const* remapKeys) override {
        constexpr int pulseTrigger = 1006;
        if (isPlaying(layer) &&
            (blockCameraTrigger(m_objectID) || (m_objectID == pulseTrigger && Config::get().noPulse))) return;
        EffectGameObject::triggerObject(layer,uniqueID,remapKeys);
    }
};
class $modify(PulseOrbRing,RingObject) {
    void spawnCircle() {
        if (!PlayLayer::get() || !Config::get().noOrbRing) RingObject::spawnCircle();
    }
};
class $modify(PulseGhostTrail,GhostTrailEffect) {
    void trailSnapshot(float dt) {
        auto play = PlayLayer::get();
        auto const& c = Config::get();
        if (play && (c.noGhostTrail || c.hidePlayer) &&
            ((play->m_player1 && play->m_player1->m_ghostTrail == this) ||
             (play->m_player2 && play->m_player2->m_ghostTrail == this))) return;
        GhostTrailEffect::trailSnapshot(dt);
    }
};
class $modify(PulsePulseEffects,GJEffectManager) {
    ccColor3B colorForPulseEffect(ccColor3B const& color, PulseEffectAction* action) {
        auto play = PlayLayer::get();
        if (play && play->m_effectManager == this && Config::get().noPulse) return color;
        return GJEffectManager::colorForPulseEffect(color,action);
    }
};
class $modify(PulseShaders,ShaderLayer) {
    void performCalculations() {
        auto const& c = Config::get();
        if (isPlaying(m_gameLayer) && (c.noShaders || c.layoutMode)) {
            m_state.m_usesShaders = false;
        } else {
            ShaderLayer::performCalculations();
        }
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
    void spawnPortalCircle(cocos2d::ccColor3B color, float startRadius) {
        if (!Config::get().quietPortalCircle || !activePlayer()) {
            PlayerObject::spawnPortalCircle(color,startRadius);
        }
    }
};

#include <Geode/modify/HardStreak.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/CCTransitionScene.hpp>
#include <Geode/fmod/fmod.hpp>
#include "Practice.hpp"

class $modify(PulseWave, HardStreak) {
    struct Fields {
        std::optional<ccColor3B> originalColor;
        std::optional<ccBlendFunc> originalBlend;
        std::optional<bool> originalSolid;
        ccColor3B appliedColor{};
    };

    void updateStroke(float dt) {
        auto play = PlayLayer::get();
        if (!play || ((!play->m_player1 || play->m_player1->m_waveTrail != this) &&
                     (!play->m_player2 || play->m_player2->m_waveTrail != this))) {
            HardStreak::updateStroke(dt);
            return;
        }

        auto& f = *m_fields.self();
        auto const& c = Config::get();
        constexpr ccBlendFunc solidBlend{GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA};
        auto currentBlend = getBlendFunc();
        auto usesSolidBlend = currentBlend.src == solidBlend.src && currentBlend.dst == solidBlend.dst;
        if (c.solidWave) {
            if (!f.originalBlend || !usesSolidBlend) f.originalBlend = currentBlend;
            if (!f.originalSolid || !m_isSolid) f.originalSolid = m_isSolid;
            m_isSolid = true;
            setBlendFunc(solidBlend);
        } else if (f.originalBlend) {
            if (usesSolidBlend) setBlendFunc(*f.originalBlend);
            if (m_isSolid) m_isSolid = *f.originalSolid;
            f.originalBlend.reset();
            f.originalSolid.reset();
        }

        auto currentColor = getColor();
        auto colorMatches = f.appliedColor.r == currentColor.r && f.appliedColor.g == currentColor.g &&
            f.appliedColor.b == currentColor.b;
        if (c.customWave) {
            if (!f.originalColor || !colorMatches) f.originalColor = currentColor;
            auto color = pulse::rgba(c.colors[pulse::Wave]);
            f.appliedColor = {color.r, color.g, color.b};
            setColor(f.appliedColor);
        } else if (f.originalColor) {
            if (colorMatches) setColor(*f.originalColor);
            f.originalColor.reset();
        }

        auto oldPulse = m_pulseSize;
        auto width = c.customWave ? c.waveWidth / 100.f : 1.f;
        if (c.customWave || c.waveNoPulse) {
            m_pulseSize = (c.waveNoPulse ? 1.f : oldPulse) * width;
        }
        HardStreak::updateStroke(dt);
        if (c.solidWave) setBlendFunc(solidBlend);
        if (c.customWave || c.waveNoPulse) m_pulseSize = oldPulse;
    }
};

class $modify(PulseSongScreen, LevelInfoLayer) {
    struct Fields {
        bool requested = false;
        int pollsRemaining = 0;
    };

    void downloadLevelSongs(float) {
        auto& f = *m_fields.self();
        auto stop = [this] { unschedule(schedule_selector(PulseSongScreen::downloadLevelSongs)); };
        if (f.requested || !Config::get().autoDownload ||
            !GameManager::get()->getGameVariable(GameVar::ShownMusicTOS)) {
            stop();
            return;
        }

        auto button = m_songWidget ? m_songWidget->m_downloadBtn : nullptr;
        if (button && button->isVisible() && button->isEnabled()) {
            f.requested = true;
            stop();
            button->activate();
            return;
        }
        if (--f.pollsRemaining <= 0) stop();
    }

    void checkLevelSongs() {
        if (!Config::get().autoDownload || m_fields->requested) return;
        // Wait for the level page to populate the game's own download button.
        m_fields->pollsRemaining = 60;
        schedule(schedule_selector(PulseSongScreen::downloadLevelSongs), .25f);
    }
    void onEnterTransitionDidFinish() {
        LevelInfoLayer::onEnterTransitionDidFinish();
        checkLevelSongs();
    }
    void levelDownloadFinished(GJGameLevel* level) {
        LevelInfoLayer::levelDownloadFinished(level);
        checkLevelSongs();
    }
};

namespace {
void setGameAudioSpeed(float multiplier) {
    static FMOD::ChannelGroup* modifiedGroup = nullptr;
    static float originalPitch = 1.f;
    static float appliedPitch = 1.f;
    if (multiplier == 1.f && !modifiedGroup) return;

    auto audio = FMODAudioEngine::sharedEngine();
    FMOD::ChannelGroup* master = nullptr;
    if (!audio || !audio->m_system || audio->m_system->getMasterChannelGroup(&master) != FMOD_OK || !master) {
        modifiedGroup = nullptr;
        return;
    }

    float currentPitch = 1.f;
    if (master->getPitch(&currentPitch) != FMOD_OK) return;
    if (multiplier == 1.f) {
        if (modifiedGroup == master && currentPitch == appliedPitch) master->setPitch(originalPitch);
        modifiedGroup = nullptr;
        return;
    }

    if (modifiedGroup != master || currentPitch != appliedPitch) originalPitch = currentPitch;
    auto target = originalPitch * multiplier;
    if (target != currentPitch && master->setPitch(target) != FMOD_OK) return;
    modifiedGroup = master;
    appliedPitch = target;
}

} // namespace

class $modify(PulseGameSpeed, CCScheduler) {
    void update(float dt) {
        auto const& config = Config::get();
        auto multiplier = config.speed / 100.f;
        setGameAudioSpeed(config.speedhackAudio ? multiplier : 1.f);
        CCScheduler::update(dt * multiplier);
    }
};

class $modify(PulseTransitionSpeed, CCTransitionScene) {
    bool initWithDuration(float duration, CCScene* scene) {
        return CCTransitionScene::initWithDuration(duration * 100.f / Config::get().transitionSpeed,scene);
    }
};

void pulse::refreshFpsOverride() {
    static std::optional<double> originalInterval;
    auto const& c = Config::get();
    auto director = CCDirector::get();
    auto app = CCApplication::sharedApplication();
    if (c.fpsOverride) {
        if (!originalInterval) originalInterval = director->getAnimationInterval();
        app->toggleVerticalSync(false);
        director->setAnimationInterval(1.0 / c.targetFps);
    } else if (originalInterval) {
        app->toggleVerticalSync(GameManager::get()->getGameVariable(GameVar::VerticalSync));
        director->setAnimationInterval(*originalInterval);
        originalInterval.reset();
    }
}

class $modify(PulseVideoMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        pulse::refreshFpsOverride();
        return true;
    }
};

class $modify(PulseChestAnimation, CCActionInterval) {
    void step(float dt) override {
        if (Config::get().quickChests) {
            auto target = getTarget();
            for (auto node = target; node; node = node->getParent()) {
                auto chest = typeinfo_cast<RewardUnlockLayer*>(node);
                if (!chest) continue;
                // Keep the popup's 10-second connection timeout on its normal clock.
                if (chest->m_chestSprite && (node != target || getDuration() < 5.f)) dt *= 4.f;
                break;
            }
        }
        CCActionInterval::step(dt);
    }
};
