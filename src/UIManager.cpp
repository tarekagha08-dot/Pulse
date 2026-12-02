#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ColorPickPopup.hpp>
#include <cmath>
#include <charconv>
#include <utility>
#include <Geode/ui/TextInput.hpp>
#include "Replay.hpp"
#include "Keys.hpp"
#include "Config.hpp"
#include "Practice.hpp"
using namespace geode::prelude;
namespace pulse {void capture(cocos2d::CCNode*,int);}
using pulse::Config;
namespace {
using namespace pulse;
constexpr char const* keys[]={"Unbound","F6","F7","F8"};
constexpr ccColor3B teal{90,224,215}, pale{221,230,239}, muted{151,171,193};
enum Control {
    TintToggle = 400, AutoSafeToggle, IndicatorToggle, CleanPracticeToggle, AutoDownloadToggle,
    TrailToggle, SolidWaveToggle, CustomWaveToggle, FpsToggle, PercentageToggle, SpeedAudioToggle, VSyncToggle, ApplySpeed, ApplyTintTime, ApplyInterfaceScale, ApplyTransitionSpeed, ApplyTrailSamples, FirstColor = 425,
    ChallengeToggle = 450, KeymasterToggle, MainLevelsToggle, TreasureRoomToggle, IconsToggle,
    ShopsToggle, VaultsToggle, SliderLimitToggle, TextLengthToggle, MusicCustomizerToggle,
    ApplyMenuSong, ApplyPracticeSong, TrailClicksToggle, DeathObjectOnlyToggle, DeathOnNoclipToggle,
    UnlimitedCheckpointsToggle, ApplyRespawnDelay, CopyLevelID, CloseConsole, LayoutModeToggle, QuickChestsToggle, TrailPressesToggle,
    FirstDropdown = 600, FirstCosmetic = 700
};
enum Section { StartPosArrows, HitboxColors, HudSettings, BypassSettings, InterfaceSettings, Keybinds, ConfirmActions, SectionCount };
struct CosmeticOption {
    char const* name;
    bool Config::* setting;
};
constexpr CosmeticOption cosmetics[] = {
    {"Hide pause menu",&Config::hidePause},
    {"No camera",&Config::noCamera},
    {"No camera zoom",&Config::noCameraZoom},
    {"No mirror",&Config::noMirror},
    {"No shake",&Config::quietShake},
    {"No shaders",&Config::noShaders},
    {"No pulse",&Config::noPulse},
    {"Hide player",&Config::hidePlayer},
    {"No death effect",&Config::quietDeath},
    {"No respawn flash",&Config::quietSpawn},
    {"No spider dash",&Config::quietSpider},
    {"No ghost trail",&Config::noGhostTrail},
    {"No trail",&Config::noTrail},
    {"No wave pulse",&Config::waveNoPulse},
    {"No glow",&Config::noGlow},
    {"No particles",&Config::noParticles},
    {"No orb ring",&Config::noOrbRing},
    {"No portal circle",&Config::quietPortalCircle},
    {"No portal lightning",&Config::noPortalLightning},
    {"No robot fire",&Config::noRobotFire},
    {"No swing fire",&Config::noSwingFire},
    {"No ship fire",&Config::noShipFire},
};
constexpr std::array colorNames{
    "Hazards", "Solids", "Passable", "Touchables", "Player outer", "Player inner", "Player rotated",
    "Noclip tint color", "Wave trail color", "Held-input color", "Press marker color"
};
class Console final : public Popup {
    CCNode* content=nullptr;
    CCMenu* buttons=nullptr;
    static constexpr float width = 886.f, height = 500.f;
    static constexpr float columnX(int col) { return 13.f + 146.f * col; }
    bool closing=false, captureAlt=false, captureKey=false;
    int chosenKey=0;
    TextInput* search=nullptr;
    TextInput* speedInput=nullptr;
    TextInput* tintTimeInput=nullptr;
    TextInput* interfaceScaleInput=nullptr;
    TextInput* transitionSpeedInput=nullptr;
    TextInput* trailSamplesInput=nullptr;
    TextInput* respawnDelayInput=nullptr;
    std::array<TextInput*, 2> songInputs{};
    std::array<bool,SectionCount> expanded{}, searchExpanded{};
    std::string query;
    std::vector<std::pair<std::string,CCLabelBMFont*>> captions;
    static ccColor3B accent() {
        constexpr ccColor3B colors[]={teal,{255,173,92},{189,162,255}};
        return colors[Config::get().theme];
    }
    static std::string lower(std::string s) {
        for(auto& ch:s) ch=static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        return s;
    }
    void highlight() {
        for(auto& [name,l]:captions) l->setOpacity(query.empty() || name.find(query)!=std::string::npos?255:100);
    }
    void searchChanged(std::string const& text) {
        bool wasSearching = !query.empty();
        query = lower(text);
        if (wasSearching != !query.empty()) {
            searchExpanded.fill(true);
            if (query.empty()) {
                if (!expanded[Keybinds]) captureKey = false;
                if (!expanded[InterfaceSettings]) captureAlt = false;
            }
            render();
        } else {
            highlight();
        }
    }
    void place(bool opening) {
        auto win=CCDirector::get()->getWinSize();
        float sc=std::min({Config::get().uiScale/100.f,(win.width-8)/width,(win.height-6)/height});
        m_mainLayer->stopAllActions();
        m_mainLayer->setScale(sc);
        auto dest=CCPoint{win.width/2,win.height-2-height*.5f*sc};
        m_mainLayer->setPosition(dest);
        if(opening && Config::get().animMs) {
            m_mainLayer->setPositionY(win.height+height*.5f*sc);
            m_mainLayer->runAction(CCEaseSineOut::create(CCMoveTo::create(Config::get().animMs/1000.f,dest)));
        }
    }
    struct Range { Slider* slider; CCLabelBMFont* label; int* field; int lo,hi; };
    std::vector<Range> ranges;
    static CCLabelBMFont* caption(CCNode* parent,std::string const& text,float x,float y,
                                  float scale,ccColor3B color,float maxWidth) {
        auto l=CCLabelBMFont::create(text.c_str(),"bigFont.fnt");
        l->setScale(std::min(scale,maxWidth/std::max(1.f,l->getContentWidth())));
        l->setColor(color); l->setAnchorPoint({0,.5f}); l->setPosition({x,y}); parent->addChild(l);
        return l;
    }
    static void panel(CCNode* parent,float x,float y,float width,float height,ccColor4F fill) {
        auto node=CCDrawNode::create();
        CCPoint corners[]={{x,y},{x+width,y},{x+width,y+height},{x,y+height}};
        node->drawPolygon(corners,4,fill,0,fill);
        parent->addChild(node);
    }
    static ccColor4F accentFill(float opacity = 1.f) {
        auto color = accent();
        return {color.r / 255.f, color.g / 255.f, color.b / 255.f, opacity};
    }
    void button(std::string const& name, float x, float y, float width, int tag,
                bool active = false, bool toggle = false, int chevron = 0) {
        auto face = CCNode::create();
        face->setContentSize({width, 12.f});
        panel(face, 0, 0, width, 12.f, active ? ccColor4F{.11f,.25f,.28f,1} : ccColor4F{.105f,.14f,.19f,1});
        if (toggle) {
            panel(face, 5, 3.f, 6, 6, active ? accentFill() : ccColor4F{.30f,.37f,.46f,1});
            if (!active) panel(face, 6, 4.f, 4, 4, {.105f,.14f,.19f,1});
        }
        float inset = toggle ? 15.f : 5.f;
        captions.emplace_back(lower(name),caption(face,name,inset,6.f,.28f,active?accent():pale,width-inset-(chevron ? 16.f : 4.f)));
        if (chevron) {
            auto icon = CCDrawNode::create();
            auto stroke = accentFill(.85f);
            float center = width - 8.f;
            float tip = 6.f + 1.6f * chevron;
            float edge = 6.f - 1.6f * chevron;
            icon->drawSegment({center-3,edge},{center,tip},.55f,stroke);
            icon->drawSegment({center,tip},{center+3,edge},.55f,stroke);
            face->addChild(icon);
        }
        auto item = CCMenuItemSpriteExtra::create(face, this, menu_selector(Console::action));
        item->setTag(tag);
        item->setPosition({x + width * .5f, y});
        buttons->addChild(item);
    }
    TextInput* smallInput(float x, float y, float inputWidth, char const* placeholder) {
        constexpr float scale = .58f;
        auto input = TextInput::create(inputWidth,placeholder);
        input->setScale(scale);
        input->setPosition({x + inputWidth*scale*.5f + 2.f,y});
        content->addChild(input,4);
        return input;
    }
    TextInput* applyField(int col, float y, char const* placeholder, Control apply, float inputWidth = 90.f) {
        float x = columnX(col);
        auto input = smallInput(x,y,inputWidth,placeholder);
        button("Apply",x + inputWidth*input->getScale() + 7.f,y,39,apply);
        return input;
    }
    void range(int col,float y,char const* name,int& val,int lo,int hi) {
        float x=15+col*146;
        panel(content,x-2,y-20,132,30,{.12f,.15f,.19f,.94f});
        captions.emplace_back(lower(name),caption(content,name,x,y,.28f,muted,94));
        auto readout=caption(content,std::to_string(val),x+98,y,.29f,teal,31);
        auto slider=Slider::create(this,menu_selector(Console::slide),.51f);
        slider->setPosition({x+65,y-13}); slider->setValue(float(val-lo)/(hi-lo));
        content->addChild(slider); ranges.push_back({slider,readout,&val,lo,hi});
    }
    void slide(CCObject*) {
        auto& c = Config::get();
        for (auto& r : ranges) {
            int v=static_cast<int>(std::lround(r.lo+(r.hi-r.lo)*r.slider->getValue()));
            if (v == *r.field) continue;
            *r.field = v;
            r.label->setString(std::to_string(v).c_str());
            c.save();
            if (r.field == &c.targetFps && c.fpsOverride) pulse::refreshFpsOverride();
            if (r.field == &c.percentageDecimals && c.accuratePercentage) {
                if (auto play = PlayLayer::get(); play && play->m_percentageLabel) play->updateProgressbar();
            }
            return;
        }
    }
    TextInput* integerField(int col, float y, char const* name, int value, Control apply) {
        float x = 13.f + 146.f * col;
        captions.emplace_back(lower(name), caption(content,name,x + 2.f,y,.29f,pale,128));
        auto input = applyField(col,y - 16.f,"Value",apply);
        input->setCommonFilter(CommonFilter::Uint);
        input->setMaxCharCount(3);
        input->setString(std::to_string(value));
        return input;
    }
    bool applyInteger(TextInput* input, int& setting, int min, int max) {
        auto value = input->getString();
        int number = 0;
        auto [end, error] = std::from_chars(value.data(),value.data() + value.size(),number);
        if (error != std::errc{} || end != value.data() + value.size() || number < min || number > max) {
            Notification::create(fmt::format("Enter a whole number from {} to {}",min,max))->show();
            return false;
        }
        setting = number;
        input->unfocus();
        input->setString(std::to_string(number));
        Config::get().save();
        return true;
    }
    void respawnDelayField(int col, float y) {
        float x = columnX(col);
        constexpr auto name = "Respawn delay (seconds)";
        captions.emplace_back(lower(name),caption(content,name,x + 2.f,y,.29f,pale,128));
        respawnDelayInput = applyField(col,y - 16.f,"Default",ApplyRespawnDelay);
        respawnDelayInput->setFilter("0123456789.");
        respawnDelayInput->setMaxCharCount(8);
        if (auto delay = Config::get().respawnDelayMs; delay >= 0) {
            respawnDelayInput->setString(fmt::format("{:.3f}",delay / 1000.0));
        }
    }
    void applyRespawnDelay() {
        auto input = respawnDelayInput->getString();
        double seconds = 0.;
        if (!input.empty()) {
            auto [end, error] = std::from_chars(input.data(),input.data() + input.size(),seconds,std::chars_format::fixed);
            if (error != std::errc{} || end != input.data() + input.size() || seconds < 0. ||
                seconds > Config::maxRespawnDelayMs / 1000.) {
                Notification::create("Enter 0 to 10 seconds, or clear the field for the game default")->show();
                return;
            }
        }
        auto& c = Config::get();
        c.respawnDelayMs = input.empty() ? -1 : static_cast<int>(std::lround(seconds * 1000.));
        c.save();
        respawnDelayInput->unfocus();
        if (!input.empty()) respawnDelayInput->setString(fmt::format("{:.3f}",c.respawnDelayMs / 1000.0));
    }
    void colorButton(int col, float y, OverlayColor slot) {
        auto color = rgba(Config::get().colors[slot]);
        float x = 13.f + col * 146.f;
        button(colorNames[slot], x, y, 132.f, FirstColor + static_cast<int>(slot));
        auto swatch = CCDrawNode::create();
        CCPoint corners[] = {{x + 117, y - 4}, {x + 125, y - 4}, {x + 125, y + 4}, {x + 117, y + 4}};
        ccColor4F fill{color.r / 255.f, color.g / 255.f, color.b / 255.f, 1.f};
        swatch->drawPolygon(corners, 4, fill, .4f, {.82f,.88f,.94f,1.f});
        content->addChild(swatch,4);
    }
    void pickColor(OverlayColor slot) {
        auto color = rgba(Config::get().colors[slot]);
        auto picker = (slot == Wave || slot == NoclipTint) ? ColorPickPopup::create(ccColor3B{color.r,color.g,color.b}) :
            ColorPickPopup::create(color);
        picker->setCallback([owner = Ref<Console>(this), slot](ccColor4B const& value) {
            auto& settings = Config::get();
            settings.colors[slot] = (std::uint32_t(value.r) << 24) | (std::uint32_t(value.g) << 16) |
                (std::uint32_t(value.b) << 8) | value.a;
            settings.save();
            if (!owner->closing && owner->getParent()) owner->render();
        });
        search->unfocus();
        picker->show();
    }
    void speedhack(int col, float y) {
        auto const& c = Config::get();
        float x = 13.f + 146.f * col;
        captions.emplace_back("speedhack",caption(content,"Speedhack",x,y,.32f,pale,125));
        speedInput = applyField(col,y - 16.f,"1.0x",ApplySpeed);
        speedInput->setFilter("0123456789.xX");
        speedInput->setMaxCharCount(8);
        speedInput->setString(fmt::format("{:.{}f}x",c.speed / 100.0,c.speed % 10 == 0 ? 1 : 2));
        button("Sync audio to speed",x,y - 33.f,132,SpeedAudioToggle,c.speedhackAudio,true);
    }
    bool applySpeed() {
        if (!speedInput) return false;
        auto input = speedInput->getString();
        std::string_view value(input);
        if (!value.empty() && (value.back() == 'x' || value.back() == 'X')) value.remove_suffix(1);
        double multiplier = 0.;
        auto [end, error] = std::from_chars(value.data(),value.data() + value.size(),multiplier,std::chars_format::fixed);
        if (error != std::errc{} || end != value.data() + value.size() || multiplier < .1 || multiplier > 10.) {
            Notification::create("Enter a Speedhack multiplier from 0.1x to 10.0x")->show();
            return false;
        }
        Config::get().speed = static_cast<int>(std::lround(multiplier * 100.));
        speedInput->unfocus();
        return true;
    }
    void tintTimeField(int col, float y) {
        float x = columnX(col);
        captions.emplace_back("tint time (seconds)",caption(content,"Tint time (seconds)",x,y,.32f,pale,125));
        tintTimeInput = applyField(col,y - 16.f,"0.18",ApplyTintTime);
        tintTimeInput->setFilter("0123456789.");
        tintTimeInput->setMaxCharCount(8);
        auto value = fmt::format("{:.3f}", Config::get().tintTime / 1000.0);
        while (value.back() == '0' && value[value.size() - 2] != '.') value.pop_back();
        tintTimeInput->setString(value);
    }
    bool applyTintTime() {
        if (!tintTimeInput) return false;
        auto value = tintTimeInput->getString();
        double seconds = 0.;
        auto [end, error] = std::from_chars(value.data(),value.data() + value.size(),seconds,std::chars_format::fixed);
        if (error != std::errc{} || end != value.data() + value.size() || seconds < .02 || seconds > 1.) {
            Notification::create("Enter a tint time from 0.02 to 1.0 seconds")->show();
            return false;
        }
        Config::get().tintTime = static_cast<int>(std::lround(seconds * 1000.));
        tintTimeInput->unfocus();
        return true;
    }
    void songField(int col, int index, int id, float y) {
        float x = columnX(col);
        auto name = index == 0 ? "Menu song ID" : "Practice song ID";
        captions.emplace_back(lower(name),caption(content,name,x,y,.29f,pale,130));
        auto input = applyField(col,y - 16.f,"0 = default",index == 0 ? ApplyMenuSong : ApplyPracticeSong,112.f);
        input->setFilter("0123456789");
        input->setMaxCharCount(10);
        input->setString(std::to_string(id));
        songInputs[index] = input;
    }
    bool applySong(int index) {
        if (!songInputs[index]) return false;
        auto value = songInputs[index]->getString();
        int id = 0;
        auto [end,error] = std::from_chars(value.data(),value.data() + value.size(),id);
        if (error != std::errc{} || end != value.data() + value.size() || id < 0) {
            Notification::create("Enter a song ID, or 0 for the default")->show();
            return false;
        }
        if (id && !MusicDownloadManager::sharedState()->isSongDownloaded(id)) {
            Notification::create("Download that song in Geometry Dash first")->show();
            return false;
        }
        auto game = GameManager::get();
        if (index == 0) {
            game->m_customMenuSongID = id;
            if (!PlayLayer::get() && !LevelEditorLayer::get()) game->playMenuMusic();
        } else {
            game->m_customPracticeSongID = id;
            if (auto play = PlayLayer::get(); play && play->m_isPracticeMode && !play->m_practiceMusicSync) {
                play->startMusic();
            }
        }
        songInputs[index]->unfocus();
        return true;
    }
    void render() {
        captions.clear();
        ranges.clear();
        interfaceScaleInput = nullptr;
        content->removeAllChildrenWithCleanup(true);
        buttons = CCMenu::create();
        buttons->setPosition({0,0});
        content->addChild(buttons,3);

        auto background = CCNode::create();
        content->addChild(background,-1);
        panel(content,4,height-34,width-8,30,{.073f,.105f,.157f,1});
        panel(content,4,height-35,width-8,1,accentFill(.67f));
        caption(content,"PULSE",16,height-19,.42f,pale,102);
        button("Close",width-65,height-19,50,CloseConsole);

        std::array<float,6> y;
        y.fill(height-48);
        auto section = [&](int col, char const* title) {
            auto x = columnX(col);
            panel(content,x,y[col]-8,2,15,accentFill(.9f));
            caption(content,title,x+6,y[col],.32f,accent(),126);
            y[col] -= 20.f;
        };
        auto dropdown = [&](int col, char const* label, Section group) {
            bool open = (query.empty() ? expanded : searchExpanded)[group];
            button(label,columnX(col),y[col],132,FirstDropdown + static_cast<int>(group),open,false,open ? 1 : -1);
            y[col] -= 17.f;
            return open;
        };
        auto toggle = [&](int col, char const* label, int tag, bool value) {
            button(label,columnX(col),y[col],132,tag,value,true);
            y[col] -= 13.f;
        };
        auto command = [&](int col, std::string const& label, int tag, bool active = false) {
            button(label,columnX(col),y[col],132,tag,active);
            y[col] -= 13.f;
        };
        auto slider = [&](int col, char const* label, int& value, int min, int max) {
            range(col,y[col],label,value,min,max);
            y[col] -= 31.f;
        };
        auto integer = [&](int col, char const* label, int value, Control apply) {
            auto input = integerField(col,y[col],label,value,apply);
            y[col] -= 31.f;
            return input;
        };
        auto color = [&](int col, OverlayColor slot) {
            colorButton(col,y[col],slot);
            y[col] -= 13.f;
        };

        auto& c = Config::get();
        section(0,"Practice");
        toggle(0,"StartPos switcher",82,c.startSwitcher);
        toggle(0,"Smart StartPos",85,c.smartStart);
        if (dropdown(0,"StartPos arrows",StartPosArrows)) {
            toggle(0,"Show arrows",83,c.startArrows);
            toggle(0,"Disable StartPos in practice",84,c.startNoPractice);
            slider(0,"Arrow scale (%)",c.startScale,50,160);
        }
        toggle(0,"Infinite practice checkpoints",UnlimitedCheckpointsToggle,c.unlimitedCheckpoints);
        toggle(0,"Practice music sync",19,c.practiceMusic);
        toggle(0,"One-attempt completion",CleanPracticeToggle,c.cleanPractice);
        respawnDelayField(0,y[0]);
        y[0] -= 31.f;

        section(0,"Run protection");
        toggle(0,"Auto safe mode",AutoSafeToggle,c.autoSafe);
        toggle(0,"Manual safe mode",54,c.manualSafe);
        toggle(0,"Cheat indicator",IndicatorToggle,c.cheatIndicator);
        command(0,"Disable cheats",55);

        section(0,"Automation");
        toggle(0,"Auto-deafen (Discord F10)",15,c.audio);
        toggle(0,"Auto-undeafen",16,c.restore);
        slider(0,"Deafen at (%)",c.threshold,1,100);
        toggle(0,"Auto-download songs",AutoDownloadToggle,c.autoDownload);
        toggle(0,"Quick Chests",QuickChestsToggle,c.quickChests);
        command(0,std::string("Noclip key: ")+keys[c.key],17);
        command(0,"Copy level ID",CopyLevelID);

        section(1,"Noclip & hitboxes");
        toggle(1,"Layout mode",LayoutModeToggle,c.layoutMode);
        toggle(1,"Noclip",11,c.noclip);
        toggle(1,"Noclip player 1",80,c.noclipP1);
        toggle(1,"Noclip player 2",81,c.noclipP2);
        toggle(1,"Noclip tint",TintToggle,c.noclipTint);
        slider(1,"Tint opacity (%)",c.tintOpacity,0,100);
        tintTimeField(1,y[1]);
        y[1] -= 29.f;
        color(1,NoclipTint);
        toggle(1,"Show hitboxes",13,c.live);
        toggle(1,"Hitboxes on death",14,c.death);
        toggle(1,"Death object only",DeathObjectOnlyToggle,c.deathObjectOnly);
        toggle(1,"Show during noclip",DeathOnNoclipToggle,c.deathOnNoclip);
        toggle(1,"Hitbox trail",TrailToggle,c.hitboxTrail);
        toggle(1,"Highlight held inputs",TrailClicksToggle,c.trailClicks);
        toggle(1,"Mark jump presses",TrailPressesToggle,c.trailPresses);
        toggle(1,"Collision outlines",12,c.contact);
        trailSamplesInput = integer(1,"Trail samples",c.trailLength,ApplyTrailSamples);
        slider(1,"Collision flash (ms)",c.duration,200,500);
        if (dropdown(1,"Hitbox colors",HitboxColors)) {
            for (int i = 0; i <= PlayerRotated; ++i) color(1,static_cast<OverlayColor>(i));
            color(1,TrailClick);
            color(1,TrailPress);
        }

        constexpr char const* cosmeticSections[] = {"Screen & camera","Player","Effects"};
        for (int i = 0; i < static_cast<int>(std::size(cosmetics)); ++i) {
            if (i % 7 == 0 && i < 7 * static_cast<int>(std::size(cosmeticSections))) section(2,cosmeticSections[i / 7]);
            auto const& option = cosmetics[i];
            toggle(2,option.name,FirstCosmetic+i,c.*option.setting);
        }
        section(2,"Wave");
        toggle(2,"Solid wave trail",SolidWaveToggle,c.solidWave);
        toggle(2,"Custom wave trail",CustomWaveToggle,c.customWave);
        color(2,Wave);
        slider(2,"Wave width (%)",c.waveWidth,25,300);

        if (dropdown(3,"HUD",HudSettings)) {
            toggle(3,"Show HUD",10,c.hud);
            for (int i = 0; i < Count; ++i) {
                if (!availableMetric(i)) continue;
                auto x = columnX(3);
                button(metricNames[i],x,y[3],80,100+i,c.visible&(1<<i),true);
                button(anchors[c.anchor[i]],x+82,y[3],50,200+i);
                y[3] -= 13.f;
            }
            toggle(3,"Accurate percentage",PercentageToggle,c.accuratePercentage);
            slider(3,"Percentage decimals",c.percentageDecimals,0,6);
            slider(3,"HUD size (%)",c.hudScale,60,140);
            slider(3,"HUD opacity (%)",c.hudOpacity,25,100);
        }

        section(3,"Display & speed");
        toggle(3,"FPS bypass",FpsToggle,c.fpsOverride);
        slider(3,"Frame rate target",c.targetFps,60,360);
        toggle(3,"Vertical sync",VSyncToggle,CCApplication::sharedApplication()->getVerticalSyncEnabled());
        speedhack(3,y[3]);
        y[3] -= 46.f;
        transitionSpeedInput = integer(3,"Game transition speed (%)",c.transitionSpeed,ApplyTransitionSpeed);

        if (dropdown(4,"Bypass & editor",BypassSettings)) {
            toggle(4,"The Challenge",ChallengeToggle,c.unlockChallenge);
            toggle(4,"Keymaster room",KeymasterToggle,c.unlockKeymaster);
            toggle(4,"Main demon levels",MainLevelsToggle,c.unlockMainLevels);
            toggle(4,"Treasure Room",TreasureRoomToggle,c.unlockTreasureRoom);
            toggle(4,"Unlock icons",IconsToggle,c.unlockIcons);
            toggle(4,"Unlock shops",ShopsToggle,c.unlockShops);
            toggle(4,"Unlock vaults",VaultsToggle,c.unlockVaults);
            toggle(4,"Slider limit",SliderLimitToggle,c.editorSliderLimit);
            toggle(4,"Text length",TextLengthToggle,c.editorTextLength);
            command(4,"Toggle editor UI",60);
        }

        section(4,"Music");
        toggle(4,"Music customizer",MusicCustomizerToggle,c.musicCustomizer);
        auto game = GameManager::get();
        songField(4,0,game->m_customMenuSongID,y[4]);
        y[4] -= 31.f;
        songField(4,1,game->m_customPracticeSongID,y[4]);
        y[4] -= 31.f;

        section(4,"Replay");
        auto& r = Replay::get();
        command(4,"Record from restart",40,r.active==Replay::Record);
        command(4,"Play from restart",41,r.active==Replay::Play);
        command(4,"Stop",42);
        auto filename = smallInput(columnX(4),y[4]-2,144.f,"Replay name");
        filename->setString(r.name);
        filename->setCallback([](std::string const& name){ Replay::get().setName(name); });
        y[4] -= 20.f;
        command(4,"Save recording",43);
        command(4,"Load recording",44);
        toggle(4,"Block live inputs",45,r.block);
        toggle(4,"Auto-save on stop",46,r.autosave);
        command(4,"Open replay folder",61);
        command(4,"Clear and new",62);
        command(4,"Delete saved replay",63);

        if (dropdown(5,"Interface",InterfaceSettings)) {
            interfaceScaleInput = integer(5,"Interface scale (%)",c.uiScale,ApplyInterfaceScale);
            slider(5,"Animations (ms)",c.animMs,0,700);
            command(5,"Change color scheme",50);
            toggle(5,"Auto-select search",51,c.autoFocus);
            command(5,captureAlt ? "Press a key..." : fmt::format("Alt hotkey: {}",c.altKey?std::to_string(c.altKey):"off"),52);
            command(5,"Clear alt hotkey",53);
            command(5,"About PULSE",56);
            command(5,"Reset settings",20);
        }

        if (dropdown(5,"Keybinds",Keybinds)) {
            command(5,captureKey ? "Press keyboard key..." : chosenKey ? fmt::format("Chosen: {}",chosenKey) : "Choose keybind",70);
            toggle(5,"Disable in editor",71,c.disableEditorKeys);
            command(5,"Remove selected key",72);
            for (int i = 0; i < static_cast<int>(std::size(shortcuts)); ++i) {
                std::string name = shortcuts[i].name;
                if (c.bindings[i]) name += fmt::format(" [{}]",c.bindings[i]);
                command(5,name,300+i,c.bindings[i]!=0);
            }
        }

        if (dropdown(5,"Confirm actions",ConfirmActions)) {
            toggle(5,"Restart",73,c.confirmRestart);
            toggle(5,"Full restart",74,c.confirmFull);
            toggle(5,"Practice mode",75,c.confirmPractice);
            toggle(5,"Normal mode",76,c.confirmNormal);
            toggle(5,"Exit level",77,c.confirmExit);
        }

        section(0,"Screenshot");
        command(0,"Capture screenshot",57);
        constexpr char const* modes[] = {"Save + copy","Clipboard","File"};
        command(0,std::string("Mode: ")+modes[c.captureMode],58);
        command(0,"Open capture folder",59);
        float bottom = std::max(4.f,*std::min_element(y.begin(),y.end()));
        panel(background,4,bottom,width-8,height-4-bottom,{.028f,.047f,.068f,.96f});
        for (int col = 1; col < static_cast<int>(y.size()); ++col)
            panel(background,8.f+146.f*col,bottom+6,1,height-49-bottom,{.14f,.21f,.28f,1});
        highlight();
    }
    void action(CCObject* sender) {
        auto tag=static_cast<CCNode*>(sender)->getTag();
        auto& c=Config::get(); auto p=PlayLayer::get();
        if (tag == CloseConsole) { onClose(nullptr); return; }
        if (tag >= FirstDropdown && tag < FirstDropdown + static_cast<int>(SectionCount)) {
            auto group = static_cast<Section>(tag - FirstDropdown);
            auto& open = (query.empty() ? expanded : searchExpanded)[group];
            open = !open;
            if (!open && group == Keybinds) captureKey = false;
            if (!open && group == InterfaceSettings) captureAlt = false;
            render();
            return;
        }
        if (tag >= FirstColor && tag < FirstColor + static_cast<int>(OverlayColorCount)) {
            pickColor(static_cast<OverlayColor>(tag - FirstColor));
            return;
        }
        if (tag >= FirstCosmetic && tag < FirstCosmetic + static_cast<int>(std::size(cosmetics))) {
            auto setting = cosmetics[tag - FirstCosmetic].setting;
            c.*setting = !(c.*setting);
            if (setting == &Config::hidePause) pulse::refreshPauseVisibility();
        } else if(tag>=300 && tag<309) {
            if(!chosenKey) {Notification::create("Choose a key first")->show();return;}
            for(auto& k:c.bindings) if(k==chosenKey) k=0;
            c.bindings[tag-300]=chosenKey;
        } else if(tag>=200 && tag<200+Count && availableMetric(tag-200)) {
            auto& a=c.anchor[tag-200]; a=(a+1)%6;
        } else if(tag>=100 && tag<100+Count && availableMetric(tag-100)) {
            c.visible^=1<<(tag-100);
        } else switch(tag) {
        case 10:c.hud=!c.hud;break; case 11:c.noclip=!c.noclip;break;
        case 12:c.contact=!c.contact;break; case 13:c.live=!c.live;break;
        case 14:c.death=!c.death;break; case 15:c.audio=!c.audio;break;
        case 16:c.restore=!c.restore;break; case 17:c.key=(c.key+1)%4;break;

        case 19:c.practiceMusic=!c.practiceMusic; pulse::refreshPracticeMusic(p);break;
        case 20:c=Config{}; pulse::refreshPracticeMusic(p); pulse::refreshFpsOverride(); pulse::refreshPauseVisibility();break;
        case 40:case 41:{
            auto& r=Replay::get();
            if(!p || p->m_levelEndAnimationStarted || (tag==41 && r.events.empty())) {
                Notification::create("Open a level and select a recording for playback")->show();break;
            }
            r.armed=tag==40?Replay::Record:Replay::Play;
            p->resetLevel(); onClose(nullptr);return;
        }
        case 42:Replay::get().stop();break;
        case 43:Notification::create(Replay::get().save()?"Recording saved":"Could not save recording")->show();break;
        case 44:Notification::create(Replay::get().load()?"Recording loaded":"Could not load recording")->show();break;
        case 45:Replay::get().block=!Replay::get().block;break;
        case 46:Replay::get().autosave=!Replay::get().autosave;break;
        case 50:c.theme=(c.theme+1)%3;break; case 51:c.autoFocus=!c.autoFocus;break;
        case 52:captureAlt=true;break;case 53:c.altKey=0;captureAlt=false;break;
        case 54:c.manualSafe=!c.manualSafe;break;
        case 55:c.noclip=false;c.speed=100;c.layoutMode=false;Replay::get().stop();break;
        case 57:pulse::capture(this,c.captureMode);break;
        case 58:c.captureMode=(c.captureMode+1)%3;break;
        case 59:case 61:{
            auto dir=geode::Mod::get()->getSaveDir()/(tag==59?"screenshots":"replays");
            auto filesystemDir = dir.toStdPath();
            if (filesystemDir.isOk()) {
                std::error_code ec;
                std::filesystem::create_directories(filesystemDir.unwrap(),ec);
                if (!ec) geode::utils::file::openFolder(dir);
            }
            break;
        }
        case 60:if(auto editor=LevelEditorLayer::get();editor && editor->m_editorUI)
            editor->m_editorUI->setVisible(!editor->m_editorUI->isVisible());break;
        case 62:geode::createQuickPopup("Clear recording","Clear the current in-memory replay?","Cancel","Clear",[](auto*,bool ok){
            if(ok){auto& r=Replay::get();r.stop();r.events.clear();}
        });return;
        case 63:{
            auto path = Replay::get().path().toStdPath();
            if (path.isErr()) {
                Notification::create("Replay file unavailable")->show();
                return;
            }
            auto target = std::move(path).unwrap();
            geode::createQuickPopup("Delete replay",fmt::format("Delete {}?",target.filename().string()),"Cancel","Delete",[target](auto*,bool ok){
                if(ok){std::error_code ec;bool removed=std::filesystem::remove(target,ec);Notification::create(removed?"Replay deleted":"Replay file unavailable")->show();}
            });return;
        }
        case 70:captureKey=true;break;case 71:c.disableEditorKeys=!c.disableEditorKeys;break;
        case 72:for(auto& k:c.bindings) if(k==chosenKey) k=0;break;
        case 73:c.confirmRestart=!c.confirmRestart;break;case 74:c.confirmFull=!c.confirmFull;break;
        case 75:c.confirmPractice=!c.confirmPractice;break;case 76:c.confirmNormal=!c.confirmNormal;break;
        case 77:c.confirmExit=!c.confirmExit;break;
        case 80:c.noclipP1=!c.noclipP1;break;case 81:c.noclipP2=!c.noclipP2;break;
        case 82:c.startSwitcher=!c.startSwitcher;break;case 83:c.startArrows=!c.startArrows;break;
        case 84:c.startNoPractice=!c.startNoPractice;break;case 85:c.smartStart=!c.smartStart;break;
        case TintToggle:c.noclipTint=!c.noclipTint;break;
        case AutoSafeToggle:c.autoSafe=!c.autoSafe;break;
        case IndicatorToggle:c.cheatIndicator=!c.cheatIndicator;break;
        case CleanPracticeToggle:c.cleanPractice=!c.cleanPractice;break;
        case AutoDownloadToggle:c.autoDownload=!c.autoDownload;break;
        case TrailClicksToggle:c.trailClicks=!c.trailClicks;break;
        case TrailPressesToggle:c.trailPresses=!c.trailPresses;break;
        case QuickChestsToggle:c.quickChests=!c.quickChests;break;
        case DeathObjectOnlyToggle:c.deathObjectOnly=!c.deathObjectOnly;break;
        case DeathOnNoclipToggle:c.deathOnNoclip=!c.deathOnNoclip;break;
        case TrailToggle:c.hitboxTrail=!c.hitboxTrail;break;
        case SolidWaveToggle:c.solidWave=!c.solidWave;break;
        case CustomWaveToggle:c.customWave=!c.customWave;break;
        case PercentageToggle:c.accuratePercentage=!c.accuratePercentage;
            if (p && p->m_percentageLabel) p->updateProgressbar();
            break;
        case ApplySpeed:if (!applySpeed()) return;break;
        case ChallengeToggle:c.unlockChallenge=!c.unlockChallenge;break;
        case KeymasterToggle:c.unlockKeymaster=!c.unlockKeymaster;break;
        case MainLevelsToggle:c.unlockMainLevels=!c.unlockMainLevels;break;
        case TreasureRoomToggle:c.unlockTreasureRoom=!c.unlockTreasureRoom;break;
        case IconsToggle:c.unlockIcons=!c.unlockIcons;break;
        case ShopsToggle:c.unlockShops=!c.unlockShops;break;
        case VaultsToggle:c.unlockVaults=!c.unlockVaults;break;
        case SliderLimitToggle:c.editorSliderLimit=!c.editorSliderLimit;break;
        case TextLengthToggle:c.editorTextLength=!c.editorTextLength;break;
        case MusicCustomizerToggle:c.musicCustomizer=!c.musicCustomizer;break;
        case ApplyMenuSong:case ApplyPracticeSong:
            if (!c.musicCustomizer || !applySong(tag == ApplyMenuSong ? 0 : 1)) return;
            break;
        case ApplyTintTime:if (!applyTintTime()) return;break;
        case ApplyInterfaceScale:
            if (applyInteger(interfaceScaleInput,c.uiScale,50,140)) place(false);
            return;
        case ApplyTransitionSpeed:
            applyInteger(transitionSpeedInput,c.transitionSpeed,25,400);
            return;
        case ApplyTrailSamples:
            applyInteger(trailSamplesInput,c.trailLength,Config::minTrailSamples,Config::maxTrailSamples);
            return;
        case UnlimitedCheckpointsToggle:c.unlimitedCheckpoints=!c.unlimitedCheckpoints;break;
        case LayoutModeToggle:c.layoutMode=!c.layoutMode;break;
        case ApplyRespawnDelay:applyRespawnDelay();return;
        case CopyLevelID: {
            int id = p && p->m_level ? static_cast<int>(p->m_level->m_levelID) : 0;
            if (id <= 0) {
                Notification::create("Play a level with a published ID to copy it")->show();
            } else {
                bool copied = geode::utils::clipboard::write(std::to_string(id));
                Notification::create(copied ? fmt::format("Copied level ID {}",id) : "Could not copy the level ID")->show();
            }
            return;
        }
        case SpeedAudioToggle:c.speedhackAudio=!c.speedhackAudio;break;
        case VSyncToggle: {
            auto app = CCApplication::sharedApplication();
            bool enable = !app->getVerticalSyncEnabled();
            GameManager::get()->setGameVariable(GameVar::VerticalSync, enable);
            if (enable) {
                c.fpsOverride = false;
                pulse::refreshFpsOverride();
            }
            app->toggleVerticalSync(enable);
            break;
        }
        case FpsToggle:c.fpsOverride=!c.fpsOverride; pulse::refreshFpsOverride();break;
        case 56:FLAlertLayer::create("Pulse","Version 0.4.18  /  MIT License","Close")->show();break;
        }
        c.save(); render();
    }
    void finishClose() { Popup::onClose(nullptr); }
public:
    bool assign(enumKeyCodes key,bool down) {
        if(captureKey && down) {
            if(key!=KEY_Escape && key!=KEY_Tab && key!=Config::get().altKey) chosenKey=static_cast<int>(key);
            captureKey=false;render();return true;
        }
        if(!captureAlt || !down) return false;
        if(key!=KEY_Escape && key!=KEY_Tab) {Config::get().altKey=static_cast<int>(key);Config::get().save();}
        captureAlt=false;render();return true;
    }
    void present() {
        m_noElasticity=true; show();place(true);
        if(Config::get().autoFocus) search->focus();
    }
    void onClose(CCObject*) override {
        if(closing) return;
        closing=true; buttons->setEnabled(false);
        search->unfocus();m_mainLayer->stopAllActions();
        if(!Config::get().animMs) {finishClose();return;}
        m_mainLayer->runAction(CCSequence::create(CCMoveBy::create(Config::get().animMs/1000.f,{0,height*m_mainLayer->getScale()}),
            CCCallFunc::create(this,callfunc_selector(Console::finishClose)),nullptr));
    }
    static Console* make() {
        auto p=new Console;
        if(!p->init(width,height)) { delete p; return nullptr; }
        p->autorelease();
        p->setID("pulse-console"); p->m_bgSprite->setVisible(false);p->setOpacity(0);p->m_closeBtn->setVisible(false);
        p->search=TextInput::create(184,"Search PULSE");
        p->search->setScale(.58f);p->search->setPosition({width-126,height-19});
        p->search->setCallback([p](std::string const& v){p->searchChanged(v);});
        p->m_mainLayer->addChild(p->search,4);
        p->content=CCNode::create(); p->content->setPosition({0,0});
        p->m_mainLayer->addChild(p->content,2); p->render(); return p;
    }
};
}
class $modify(PulseKeyboard,CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes k,bool down,bool repeat,double stamp) {
        auto scene=CCDirector::get()->getRunningScene();
        auto& c=Config::get();
        auto panel=scene?static_cast<Console*>(scene->getChildByID("pulse-console")):nullptr;
        if(panel && !repeat && panel->assign(k,down)) return true;
        if(scene && (k==KEY_Tab || (c.altKey && static_cast<int>(k)==c.altKey))) {
            if(down && !repeat) {
                if(panel) panel->onClose(nullptr);
                else if(auto p=Console::make()) p->present();
            }
            return true;
        }
        if (k == KEY_Q || k == KEY_E) {
            static bool handled[2]{};
            auto& keyHandled = handled[k == KEY_E];
            if (!down && std::exchange(keyHandled, false)) return true;
            if (!panel && down && !repeat) keyHandled = switchStart(PlayLayer::get(), k == KEY_Q ? -1 : 1);
            if (down && keyHandled) return true;
        }
        if(!panel && (PlayLayer::get() || (!c.disableEditorKeys && LevelEditorLayer::get())) && hasBinding(static_cast<int>(k))) {
            if(down && !repeat) {
                auto it=std::find(c.bindings.begin(),c.bindings.end(),static_cast<int>(k));
                auto field=shortcuts[it-c.bindings.begin()].setting;
                c.*field=!(c.*field); c.save();
            }
            return true;
        }
        if(!panel && PlayLayer::get() && c.key && k==static_cast<enumKeyCodes>(KEY_F6+c.key-1)) {
            if(down && !repeat) { c.noclip=!c.noclip; c.save(); }
            return true;
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(k,down,repeat,stamp);
    }
};
