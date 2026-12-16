#include <Geode/modify/PauseLayer.hpp>
#include "Config.hpp"
using namespace geode::prelude;

namespace {
    PauseLayer* currentPause = nullptr;
}

void pulse::refreshPauseVisibility() {
    if (currentPause) {
        currentPause->setVisible(!Config::get().hidePause);
    }
}

class $modify(PulsePause, PauseLayer) {
    void customSetup() override {
        PauseLayer::customSetup();
        currentPause = this;
        pulse::refreshPauseVisibility();
    }

    void onExit() override {
        if (currentPause == this) {
            currentPause = nullptr;
        }
        PauseLayer::onExit();
    }
    template<class F> void confirm(char const* prompt,F action) {
        Ref<PauseLayer> owner=this;
        geode::createQuickPopup("Confirm",prompt,"Cancel","Continue",[owner,action](auto*,bool ok){
            if(ok && owner->getParent()) action();
        });
    }
    void onRestart(CCObject* sender) {
        if(!pulse::Config::get().confirmRestart) return PauseLayer::onRestart(sender);
        confirm("Restart this attempt?",[this]{PauseLayer::onRestart(nullptr);});
    }
    void onRestartFull(CCObject* sender) {
        if(!pulse::Config::get().confirmFull) return PauseLayer::onRestartFull(sender);
        confirm("Restart from the beginning?",[this]{PauseLayer::onRestartFull(nullptr);});
    }
    void onPracticeMode(CCObject* sender) {
        if(!pulse::Config::get().confirmPractice) return PauseLayer::onPracticeMode(sender);
        confirm("Switch to practice mode?",[this]{PauseLayer::onPracticeMode(nullptr);});
    }
    void onNormalMode(CCObject* sender) {
        if(!pulse::Config::get().confirmNormal) return PauseLayer::onNormalMode(sender);
        confirm("Switch to normal mode?",[this]{PauseLayer::onNormalMode(nullptr);});
    }
    void onQuit(CCObject* sender) {
        if(!pulse::Config::get().confirmExit) return PauseLayer::onQuit(sender);
        confirm("Leave this level?",[this]{PauseLayer::onQuit(nullptr);});
    }
};
