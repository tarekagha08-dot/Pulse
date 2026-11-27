#include <Geode/modify/CCTextInputNode.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/LevelPage.hpp>
#include <Geode/modify/OptionsLayer.hpp>
#include <Geode/modify/SecretLayer2.hpp>
#include <Geode/modify/SliderTouchLogic.hpp>
#include "Config.hpp"
#include <string_view>
#include <utility>

using namespace geode::prelude;
using pulse::Config;

namespace {
enum class Gate { None, Creator, Vault, Challenge, Keymaster, Chamber };
thread_local Gate activeGate = Gate::None;

struct ScopedGate {
    Gate previous;
    explicit ScopedGate(Gate gate) : previous(std::exchange(activeGate, gate)) {}
    ~ScopedGate() { activeGate = previous; }
};

struct ScopedCoins {
    GJGameLevel* level;
    int original;
    explicit ScopedCoins(GJGameLevel* candidate)
        : level(Config::get().unlockMainLevels ? candidate : nullptr),
          original(level ? std::exchange(level->m_requiredCoins, 0) : 0) {}
    ~ScopedCoins() { if (level) level->m_requiredCoins = original; }
};

struct EditorTextLimit {
    int& limit;
    int original;
    explicit EditorTextLimit(int& value) : limit(value), original(value) {
        auto scene = CCDirector::get()->getRunningScene();
        if (Config::get().editorTextLength && LevelEditorLayer::get() && scene &&
            !scene->getChildByID("pulse-console")) {
            limit = std::max(limit, 8192);
        }
    }
    ~EditorTextLimit() { limit = original; }
};
}

class $modify(PulseUnlockFlags, GameManager) {
    bool getUGV(char const* key) {
        std::string_view flag(key);
        auto const& c = Config::get();
        if (c.unlockShops && (flag == "11" || flag == "20" || flag == "34" || flag == "35")) return true;
        if (c.unlockTreasureRoom && activeGate == Gate::Creator && flag == "5") return true;
        if (c.unlockChallenge && activeGate == Gate::Challenge && flag == "1") return true;
        if (c.unlockKeymaster && activeGate == Gate::Keymaster && flag == "4") return true;
        if (c.unlockVaults && activeGate == Gate::Chamber && (flag == "6" || flag == "7" || flag == "8")) return true;
        return GameManager::getUGV(key);
    }
    bool isColorUnlocked(int id, UnlockType type) {
        return Config::get().unlockIcons || GameManager::isColorUnlocked(id, type);
    }
    bool isIconUnlocked(int id, IconType type) {
        return Config::get().unlockIcons || GameManager::isIconUnlocked(id, type);
    }
};

class $modify(PulseUnlockStats, GameStatsManager) {
    int getStat(char const* key) {
        int actual = GameStatsManager::getStat(key);
        std::string_view stat(key);
        auto const& c = Config::get();
        if (stat == "13") {
            if (activeGate == Gate::Challenge && c.unlockChallenge) return std::max(200, actual);
            if (activeGate == Gate::Creator && c.unlockVaults) return std::max(50, actual);
        }
        if (stat == "12" && activeGate == Gate::Vault && c.unlockVaults) return std::max(10, actual);
        return actual;
    }
    bool isItemUnlocked(UnlockType type, int id) {
        if (type == UnlockType::GJItem) {
            auto const& c = Config::get();
            if (c.musicCustomizer && id == 16) return true;
            if (c.unlockIcons && id >= 18 && id <= 20) return true;
            if (c.unlockVaults && activeGate == Gate::Chamber && id == 4) return true;
        }
        return GameStatsManager::isItemUnlocked(type, id);
    }
};

class $modify(PulseCreatorGates, CreatorLayer) {
    bool init() {
        ScopedGate gate(Gate::Creator);
        return CreatorLayer::init();
    }
    void onSecretVault(CCObject* sender) {
        ScopedGate gate(Gate::Creator);
        CreatorLayer::onSecretVault(sender);
    }
    void onTreasureRoom(CCObject* sender) {
        ScopedGate gate(Gate::Creator);
        CreatorLayer::onTreasureRoom(sender);
    }
};

class $modify(PulseVaultGate, OptionsLayer) {
    void onSecretVault(CCObject* sender) {
        ScopedGate gate(Gate::Vault);
        OptionsLayer::onSecretVault(sender);
    }
};

class $modify(PulseChallengeGate, SecretLayer2) {
    bool init() {
        ScopedGate gate(Gate::Challenge);
        if (!SecretLayer2::init()) return false;
        if (Config::get().unlockKeymaster && (!m_secretDoorButton || !m_secretDoorButton->isVisible())) {
            auto menu = CCMenu::create();
            auto label = CCLabelBMFont::create("Keymaster", "goldFont.fnt");
            label->setScale(.55f);
            auto button = CCMenuItemExt::createSpriteExtra(label, [](auto*) {
                CCDirector::get()->replaceScene(CCTransitionFade::create(.35f, SecretLayer3::scene()));
            });
            auto size = CCDirector::get()->getWinSize();
            menu->setPosition({size.width - 49.f, 22.f});
            menu->addChild(button);
            addChild(menu, 10);
        }
        return true;
    }
    void onSecretLevel(CCObject* sender) {
        ScopedGate gate(Gate::Challenge);
        SecretLayer2::onSecretLevel(sender);
    }
    void onDoor(CCObject* sender) {
        ScopedGate gate(Gate::Keymaster);
        SecretLayer2::onDoor(sender);
    }
};

class $modify(PulseMainLevelGate, LevelPage) {
    bool init(GJGameLevel* level) {
        ScopedCoins coins(level);
        return LevelPage::init(level);
    }
    void updateDynamicPage(GJGameLevel* level) {
        ScopedCoins coins(level);
        LevelPage::updateDynamicPage(level);
    }
    void onPlay(CCObject* sender) {
        ScopedCoins coins(m_level);
        LevelPage::onPlay(sender);
    }
    void addSecretDoor() {
        ScopedGate gate(Gate::Chamber);
        LevelPage::addSecretDoor();
    }
    void onSecretDoor(CCObject* sender) {
        ScopedGate gate(Gate::Chamber);
        LevelPage::onSecretDoor(sender);
    }
};

class $modify(PulseEditorText, CCTextInputNode) {
    void updateLabel(std::string text) {
        EditorTextLimit limit(m_maxLabelLength);
        CCTextInputNode::updateLabel(text);
    }
    bool onTextFieldInsertText(CCTextFieldTTF* sender, char const* text, int length, enumKeyCodes key) {
        EditorTextLimit limit(m_maxLabelLength);
        return CCTextInputNode::onTextFieldInsertText(sender,text,length,key);
    }
};

class $modify(PulseEditorSlider, SliderTouchLogic) {
    void ccTouchMoved(CCTouch* touch, CCEvent* event) {
        auto scene = CCDirector::get()->getRunningScene();
        if (!Config::get().editorSliderLimit || !LevelEditorLayer::get() || !m_thumb || m_length <= 0.f ||
            !scene || scene->getChildByID("pulse-console")) {
            SliderTouchLogic::ccTouchMoved(touch, event);
            return;
        }
        auto pos = convertTouchToNodeSpace(touch) - m_position;
        auto offset = std::clamp(m_rotated ? pos.y : pos.x, -m_length * 5.f, m_length * 5.f);
        if (m_rotated) m_thumb->setPositionY(offset);
        else m_thumb->setPositionX(offset);
        if (m_activateThumb) m_thumb->activate();
        if (m_slider) m_slider->updateBar();
    }
};
