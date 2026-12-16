#pragma once
#include <Geode/Geode.hpp>
#include <algorithm>
#include "HudLayout.hpp"
#include "VisualSettings.hpp"
namespace pulse {
void refreshPauseVisibility();

struct Config {
    bool noclip=false, contact=true, death=false, live=false, hud=false, audio=false, restore=true;
    int threshold=70, duration=350, key=0, speed=100;
    int visible=7, hudScale=100, hudOpacity=90;
    std::array<int,Count> anchor{};
    bool quietShake=false,quietDeath=false,quietSpawn=false,quietSpider=false;
    bool quietPortalCircle = false, deathObjectOnly = false, deathOnNoclip = false;
    bool unlimitedCheckpoints = false;
    int respawnDelayMs = -1;
    static constexpr int maxRespawnDelayMs = 10000;
    bool hidePause = false, hidePlayer = false, noCamera = false, noCameraZoom = false;
    bool noGhostTrail = false, noGlow = false, noMirror = false, noOrbRing = false;
    bool layoutMode = false, noParticles = false, noPortalLightning = false, noPulse = false;
    bool noRobotFire = false, noShipFire = false, noShaders = false, noSwingFire = false, noTrail = false;
    int captureMode=0;
    int theme=0,uiScale=68,animMs=250,altKey=0;
    bool autoFocus=false,manualSafe=false;
    bool disableEditorKeys=true,confirmRestart=false,confirmFull=false,confirmPractice=false,confirmNormal=false,confirmExit=false;
    std::array<int,9> bindings{};
    bool startSwitcher=true,startArrows=true,startNoPractice=false,smartStart=false;
    bool noclipP1=true,noclipP2=true;
    int startScale=100;
    bool autoSafe = true, cheatIndicator = true, practiceMusic = false, cleanPractice = false;
    bool autoDownload = false, noclipTint = false, hitboxTrail = false;
    bool solidWave = false, customWave = false, fpsOverride = false;
    bool waveNoPulse = false, accuratePercentage = false;
    static constexpr int minTrailSamples = 4, maxTrailSamples = 480;
    int trailLength = 24, waveWidth = 100, targetFps = 144;
    int percentageDecimals = 2, tintOpacity = 19, tintTime = 180;
    bool speedhackAudio = false, trailClicks = true, trailPresses = true;
    bool quickChests = false;
    int transitionSpeed = 100;
    bool unlockChallenge = false, unlockKeymaster = false, unlockMainLevels = false;
    bool unlockTreasureRoom = false, unlockIcons = false, unlockShops = false, unlockVaults = false;
    bool editorSliderLimit = false, editorTextLength = false, musicCustomizer = false;
    std::array<std::uint32_t, OverlayColorCount> colors = defaultColors;

    static Config& get() {
        static Config c = [] {
            Config v;
            auto m=geode::Mod::get();
#define LOAD(field) v.field=m->getSavedValue<decltype(v.field)>(#field,v.field)
            LOAD(noclip); LOAD(contact); LOAD(death); LOAD(live); LOAD(hud); LOAD(audio); LOAD(restore);
            LOAD(threshold); LOAD(duration); LOAD(key); LOAD(speed);
            LOAD(visible); LOAD(hudScale); LOAD(hudOpacity);
            LOAD(quietShake); LOAD(quietDeath); LOAD(quietSpawn); LOAD(quietSpider);
            LOAD(quietPortalCircle); LOAD(deathObjectOnly); LOAD(deathOnNoclip);
            LOAD(unlimitedCheckpoints); LOAD(respawnDelayMs);
            LOAD(hidePause); LOAD(hidePlayer); LOAD(noCamera); LOAD(noCameraZoom);
            LOAD(noGhostTrail); LOAD(noGlow); LOAD(noMirror); LOAD(noOrbRing);
            LOAD(layoutMode); LOAD(noParticles); LOAD(noPortalLightning); LOAD(noPulse); LOAD(noRobotFire); LOAD(noShipFire);
            LOAD(noShaders); LOAD(noSwingFire); LOAD(noTrail);
            for(int i=0;i<Count;++i)
                v.anchor[i]=std::clamp(m->getSavedValue<int>("hud-anchor-"+std::to_string(i),0),0,5);
            v.hudScale=std::clamp(v.hudScale,60,140);
            v.hudOpacity=std::clamp(v.hudOpacity,25,100);
        LOAD(captureMode); LOAD(theme); LOAD(uiScale); LOAD(animMs); LOAD(altKey); LOAD(autoFocus); LOAD(manualSafe);
        LOAD(disableEditorKeys); LOAD(confirmRestart); LOAD(confirmFull); LOAD(confirmPractice); LOAD(confirmNormal); LOAD(confirmExit);
        LOAD(startSwitcher); LOAD(startArrows); LOAD(startNoPractice); LOAD(smartStart); LOAD(noclipP1); LOAD(noclipP2); LOAD(startScale);

        LOAD(autoSafe); LOAD(cheatIndicator); LOAD(practiceMusic); LOAD(cleanPractice);
        LOAD(autoDownload); LOAD(noclipTint); LOAD(hitboxTrail); LOAD(trailLength);
        LOAD(solidWave); LOAD(customWave); LOAD(waveWidth); LOAD(fpsOverride); LOAD(targetFps);
        LOAD(waveNoPulse); LOAD(accuratePercentage); LOAD(percentageDecimals); LOAD(tintOpacity);
        LOAD(tintTime); LOAD(speedhackAudio);
        LOAD(unlockChallenge); LOAD(unlockKeymaster); LOAD(unlockMainLevels);
        LOAD(unlockTreasureRoom); LOAD(unlockIcons); LOAD(unlockShops); LOAD(unlockVaults);
        LOAD(editorSliderLimit); LOAD(editorTextLength); LOAD(musicCustomizer);
        LOAD(trailClicks); LOAD(trailPresses); LOAD(quickChests); LOAD(transitionSpeed);
#undef LOAD
            v.threshold=std::clamp(v.threshold,1,100);
            v.duration=std::clamp(v.duration,200,500);
            v.speed=std::clamp(v.speed,10,1000);
            v.key=std::clamp(v.key,0,3);
            v.captureMode=std::clamp(v.captureMode,0,2);
            v.respawnDelayMs = std::clamp(v.respawnDelayMs,-1,maxRespawnDelayMs);
            v.uiScale=std::clamp(v.uiScale,50,140); v.animMs=std::clamp(v.animMs,0,700); v.theme=std::clamp(v.theme,0,2);
            for(size_t i=0;i<v.bindings.size();++i)
                v.bindings[i]=m->getSavedValue<int>("shortcut-"+std::to_string(i),0);
            v.startScale=std::clamp(v.startScale,50,160);
            v.trailLength = std::clamp(v.trailLength, minTrailSamples, maxTrailSamples);
            v.waveWidth = std::clamp(v.waveWidth, 25, 300);
            v.targetFps = std::clamp(v.targetFps, 60, 360);
            if (!m->getSavedValue<bool>("compact-ui-default", false)) {
                if (v.uiScale == 85) v.uiScale = 68;
                m->setSavedValue("uiScale", v.uiScale);
                m->setSavedValue("compact-ui-default", true);
            }
            for (size_t i = 0; i < v.colors.size(); ++i)
                v.colors[i] = m->getSavedValue<std::uint32_t>("overlay-color-" + std::to_string(i), defaultColors[i]);
            v.percentageDecimals = std::clamp(v.percentageDecimals, 0, 6);
            v.tintOpacity = std::clamp(v.tintOpacity, 0, 100);
            v.tintTime = std::clamp(v.tintTime, 20, 1000);
            v.transitionSpeed = std::clamp(v.transitionSpeed, 25, 400);
            if (!m->hasSavedValue("tintOpacity"))
                v.tintOpacity = (static_cast<int>(rgba(v.colors[NoclipTint]).a) * 100 + 127) / 255;
            v.visible &= ~((1 << RetiredAssisted) | (1 << RetiredPosition) | (1 << RetiredFrames));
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
        SAVE(quietPortalCircle); SAVE(deathObjectOnly); SAVE(deathOnNoclip);
        SAVE(unlimitedCheckpoints); SAVE(respawnDelayMs);
        SAVE(hidePause); SAVE(hidePlayer); SAVE(noCamera); SAVE(noCameraZoom);
        SAVE(noGhostTrail); SAVE(noGlow); SAVE(noMirror); SAVE(noOrbRing);
        SAVE(layoutMode); SAVE(noParticles); SAVE(noPortalLightning); SAVE(noPulse); SAVE(noRobotFire); SAVE(noShipFire);
        SAVE(noShaders); SAVE(noSwingFire); SAVE(noTrail);
        for(int i=0;i<Count;++i) m->setSavedValue("hud-anchor-"+std::to_string(i),anchor[i]);
        SAVE(captureMode); SAVE(theme); SAVE(uiScale); SAVE(animMs); SAVE(altKey); SAVE(autoFocus); SAVE(manualSafe);
        SAVE(disableEditorKeys); SAVE(confirmRestart); SAVE(confirmFull); SAVE(confirmPractice); SAVE(confirmNormal); SAVE(confirmExit);
        for(size_t i=0;i<bindings.size();++i) m->setSavedValue("shortcut-"+std::to_string(i),bindings[i]);
        SAVE(startSwitcher); SAVE(startArrows); SAVE(startNoPractice); SAVE(smartStart); SAVE(noclipP1); SAVE(noclipP2); SAVE(startScale);

        SAVE(autoSafe); SAVE(cheatIndicator); SAVE(practiceMusic); SAVE(cleanPractice);
        SAVE(autoDownload); SAVE(noclipTint); SAVE(hitboxTrail); SAVE(trailLength);
        SAVE(solidWave); SAVE(customWave); SAVE(waveWidth); SAVE(fpsOverride); SAVE(targetFps);
        SAVE(waveNoPulse); SAVE(accuratePercentage); SAVE(percentageDecimals); SAVE(tintOpacity);
        SAVE(tintTime); SAVE(speedhackAudio);
        SAVE(unlockChallenge); SAVE(unlockKeymaster); SAVE(unlockMainLevels);
        SAVE(unlockTreasureRoom); SAVE(unlockIcons); SAVE(unlockShops); SAVE(unlockVaults);
        SAVE(editorSliderLimit); SAVE(editorTextLength); SAVE(musicCustomizer);
        SAVE(trailClicks); SAVE(trailPresses); SAVE(quickChests); SAVE(transitionSpeed);
#undef SAVE
        for (size_t i = 0; i < colors.size(); ++i)
            m->setSavedValue("overlay-color-" + std::to_string(i), colors[i]);
    }
};
}
