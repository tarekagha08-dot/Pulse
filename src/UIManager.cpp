#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <Geode/ui/Popup.hpp>
#include <cmath>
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
class Console final : public Popup {
    CCNode* content=nullptr;
    CCMenu* buttons=nullptr;
    int page=0, dropdown=0;
    bool closing=false, captureAlt=false, captureKey=false;
    int chosenKey=0;
    TextInput* search=nullptr;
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
    void place(bool opening) {
        auto win=CCDirector::get()->getWinSize();
        float sc=std::min({Config::get().uiScale/100.f,(win.width-8)/450.f,(win.height-6)/220.f});
        m_mainLayer->stopAllActions();
        m_mainLayer->setScale(sc);
        auto dest=CCPoint{win.width/2,win.height-2-110*sc};
        m_mainLayer->setPosition(dest);
        if(opening && Config::get().animMs) {
            m_mainLayer->setPositionY(win.height+110*sc);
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
    void button(std::string const& name,float x,float y,float width,int tag,bool active=false) {
        auto face=CCNode::create(); face->setContentSize({width,15});
        panel(face,0,0,width,15,active?ccColor4F{.10f,.23f,.26f,1}:ccColor4F{.14f,.17f,.22f,1});
        captions.emplace_back(lower(name),caption(face,name,4,7.5f,.30f,active?accent():pale,width-8));
        auto item=CCMenuItemSpriteExtra::create(face,this,menu_selector(Console::action));
        item->setTag(tag); item->setPosition({x+width/2,y}); buttons->addChild(item);
    }
    void card(int col,char const* title) {
        float x=9+col*146;
        
        panel(content,x,165,140,22,{.12f,.175f,.22f,1});
        caption(content,title,x+6,176,.40f,accent(),127);
    }
    void row(int col,int index,char const* name,int tag,bool enabled) {
        button(std::string(enabled?"[+]  ":"[-]  ")+name,13+146*col,153-18*index,132,tag,enabled);
    }
    void expandable(int col,int index,char const* name,int tag,bool enabled,int section) {
        float x=13+146*col,y=153-18*index;
        button(name,x,y,107,tag,enabled);
        button(dropdown==section?"^":"v",x+110,y,22,500+section,dropdown==section);
    }
    void range(int col,float y,char const* name,int& val,int lo,int hi) {
        float x=15+col*146;
        panel(content,x-2,y-20,132,30,{.12f,.15f,.19f,.94f});
        caption(content,name,x,y,.28f,muted,94);
        auto readout=caption(content,std::to_string(val),x+98,y,.29f,teal,31);
        auto slider=Slider::create(this,menu_selector(Console::slide),.51f);
        slider->setPosition({x+65,y-13}); slider->setValue(float(val-lo)/(hi-lo));
        content->addChild(slider); ranges.push_back({slider,readout,&val,lo,hi});
    }
    void slide(CCObject*) {
        for(auto& r:ranges) {
            int v=static_cast<int>(std::lround(r.lo+(r.hi-r.lo)*r.slider->getValue()));
            if(v!=*r.field) { *r.field=v; r.label->setString(std::to_string(v).c_str()); }
        }
        Config::get().save();
        place(false);
    }
    void render() {
        captions.clear(); ranges.clear(); content->removeAllChildrenWithCleanup(true);
        buttons=CCMenu::create(); buttons->setPosition({0,0}); content->addChild(buttons,3);
        caption(content,"PULSE",11,204,.42f,accent(),55);
        button("Level",166,203,46,1,page==0);
        button("Labels",215,203,49,2,page==1);
        button("Replay",267,203,50,3,page==2);
        button("Pulse",320,203,49,4,page==3);
        button("Bindings",372,203,65,5,page==4);
        auto& c=Config::get();
        if(page==0) {
            card(0,"Run tools"); card(1,"Visual effects"); card(2,"Discord + setup");
            expandable(0,0,"Noclip",11,c.noclip,1);
            if(dropdown==1) {
                row(0,1,"Player 1",80,c.noclipP1);
                row(0,2,"Player 2",81,c.noclipP2);
                row(0,3,"Collision outlines",12,c.contact);
                caption(content,"Save protection active",15,70,.28f,muted,128);
            } else if(dropdown==2) {
                expandable(0,1,"StartPos Switcher",82,c.startSwitcher,2);
                row(0,2,"Bottom arrows",83,c.startArrows);
                row(0,3,"Disable in practice",84,c.startNoPractice);
                range(0,75,"Arrow scale (%)",c.startScale,50,160);
                caption(content,"Q / E: previous / next",15,34,.28f,muted,128);
            } else if(dropdown==3) {
                expandable(0,2,"Smart StartPos",85,c.smartStart,3);
                row(0,3,"Gamemode portals",86,c.smartMode);
                row(0,4,"Speed portals",87,c.smartSpeed);
                row(0,5,"Size portals",88,c.smartSize);
                row(0,6,"Mirror portals",89,c.smartMirror);
            } else {
                expandable(0,1,"StartPos Switcher",82,c.startSwitcher,2);
                expandable(0,2,"Smart StartPos",85,c.smartStart,3);
                range(0,94,"Game speed (%)",c.speed,25,200);
                button("Practice music sync",13,53,132,19);
                button("Restart attempt",13,35,132,30);
                button("Practice / normal mode",13,17,132,31);
            }
            row(1,0,"Live hitboxes",13,c.live); row(1,1,"Collision outlines",12,c.contact);
            row(1,2,"Actual death outlines",14,c.death); row(1,3,"Suppress shake",21,c.quietShake);
            row(1,4,"Hide death effect",22,c.quietDeath); row(1,5,"Hide spawn effect",23,c.quietSpawn);
            row(1,6,"Hide spider dash",24,c.quietSpider);
            range(1,32,"Flash time (ms)",c.duration,200,500);
            expandable(2,0,"Auto-deafen",15,c.audio,4);
            if(dropdown==4) {
                row(2,1,"Auto-undeafen",16,c.restore);
                range(2,113,"Deafen at (%)",c.threshold,1,100);
                caption(content,"Discord bind: F10",305,75,.28f,muted,129);
            }
            button(std::string("Noclip key: ")+keys[c.key],305,54,132,17);
            button("Reset settings",305,27,132,20);
        } else if(page==1) {
            card(0,"Run labels"); card(1,"Performance"); card(2,"Session");
            for(int i=0;i<Count;++i) {
                float x=13+146*(i/4),y=151-22*(i%4);
                button(metricNames[i],x,y,86,100+i,c.visible&(1<<i));
                button(anchors[c.anchor[i]],x+88,y,44,200+i);
            }
            row(0,6,"Show HUD",10,c.hud);
            range(1,52,"Label size (%)",c.hudScale,60,140);
            range(2,52,"Opacity (%)",c.hudOpacity,25,100);
            caption(content,"Click position to move a label",13,26,.24f,muted,132);
        } else if(page==2) {
            auto& r=Replay::get();
            card(0,"Transport");card(1,"Replay file");card(2,"Playback");
            button("Record from restart",13,148,132,40,r.active==Replay::Record);
            button("Play from restart",13,130,132,41,r.active==Replay::Play);
            button("Stop",13,112,132,42);
            auto filename=TextInput::create(170,"Replay name");
            filename->setScale(.72f); filename->setPosition({224,148});
            filename->setString(r.name);
            filename->setCallback([](std::string const& v){Replay::get().setName(v);});
            content->addChild(filename);
            button("Save recording",159,122,132,43);
            button("Load recording",159,104,132,44);
            row(2,0,"Block live inputs",45,r.block);
            row(2,1,"Auto-save on stop",46,r.autosave);
            button("Open replay folder",159,85,132,61);
            button("Clear and new",13,94,132,62);
            button("Delete saved replay",159,66,132,63);
        } else if(page==3) {
            card(0,"Interface");card(1,"Shortcuts");card(2,"Cheat safety");
            range(0,148,"Interface scale (%)",c.uiScale,50,140);
            range(0,105,"Animations (ms)",c.animMs,0,700);
            button("Change color scheme",13,64,132,50);
            row(0,6,"Auto-select search",51,c.autoFocus);
            button(captureAlt?"Press a key...":fmt::format("Alt hotkey: {}",c.altKey?std::to_string(c.altKey):"off"),159,148,132,52);
            button("Clear alt hotkey",159,129,132,53);
            row(2,0,"Manual safe mode",54,c.manualSafe);
            button("Disable assists",305,133,132,55);
            button("Miscellaneous",13,23,132,56);
            button("Capture screenshot",305,99,132,57);
            constexpr char const* modes[]={"Save + copy","Clipboard","File"};
            button(std::string("Mode: ")+modes[c.captureMode],305,81,132,58);
            button("Open capture folder",305,63,132,59);
            button("Toggle editor UI",159,95,132,60);
        } else {
            card(0,"Key capture");card(1,"Choose feature");card(2,"Confirm actions");
            button(captureKey?"Press keyboard key...":chosenKey?fmt::format("Chosen: {}",chosenKey):"Choose keybind",13,147,132,70);
            row(0,2,"Disable in editor",71,c.disableEditorKeys);
            button("Remove selected key",13,88,132,72);
            caption(content,"Select key, then feature",13,61,.27f,muted,132);
            for(int i=0;i<9;++i) {
                auto name=std::string(shortcuts[i].name);
                if(c.bindings[i]) name+=fmt::format(" [{}]",c.bindings[i]);
                button(name,159,153-16*i,132,300+i,c.bindings[i]!=0);
            }
            row(2,0,"Restart",73,c.confirmRestart);row(2,1,"Full restart",74,c.confirmFull);
            row(2,2,"Practice mode",75,c.confirmPractice);row(2,3,"Normal mode",76,c.confirmNormal);
            row(2,4,"Exit level",77,c.confirmExit);
        }
        highlight();
    }
    void action(CCObject* sender) {
        auto tag=static_cast<CCNode*>(sender)->getTag();
        auto& c=Config::get(); auto p=PlayLayer::get();
        if(tag>=1 && tag<=5) { page=tag-1; dropdown=0; captureAlt=captureKey=false; render(); return; }
        if(tag>=501 && tag<=504) { dropdown=dropdown==tag-500?0:tag-500; render(); return; }
        if(tag>=300 && tag<309) {
            if(!chosenKey) {Notification::create("Choose a key first")->show();return;}
            for(auto& k:c.bindings) if(k==chosenKey) k=0;
            c.bindings[tag-300]=chosenKey;
        } else if(tag>=200 && tag<200+Count) {
            auto& a=c.anchor[tag-200]; a=(a+1)%6;
        } else if(tag>=100 && tag<100+Count) {
            c.visible^=1<<(tag-100);
        } else switch(tag) {
        case 10:c.hud=!c.hud;break; case 11:c.noclip=!c.noclip;break;
        case 12:c.contact=!c.contact;break; case 13:c.live=!c.live;break;
        case 14:c.death=!c.death;break; case 15:c.audio=!c.audio;break;
        case 16:c.restore=!c.restore;break; case 17:c.key=(c.key+1)%4;break;

        case 19:if(p && p->m_isPracticeMode) p->toggleMusicInPractice();break;
        case 20:c=Config{};break;
        case 21:c.quietShake=!c.quietShake;break; case 22:c.quietDeath=!c.quietDeath;break;
        case 23:c.quietSpawn=!c.quietSpawn;break; case 24:c.quietSpider=!c.quietSpider;break;
        case 30:if(p && !p->m_levelEndAnimationStarted) p->resetLevel();break;
        case 31:if(p && !p->m_levelEndAnimationStarted) p->togglePracticeMode(!p->m_isPracticeMode);break;
        case 32:c.speed=100;break;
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
        case 55:c.noclip=false;c.speed=100;Replay::get().stop();break;
        case 57:pulse::capture(this,c.captureMode);break;
        case 58:c.captureMode=(c.captureMode+1)%3;break;
        case 59:case 61:{
            auto dir=geode::Mod::get()->getSaveDir()/(tag==59?"screenshots":"replays");
            std::error_code ec;std::filesystem::create_directories(dir,ec);
            if(!ec) geode::utils::file::openFolder(dir);break;
        }
        case 60:if(auto editor=LevelEditorLayer::get();editor && editor->m_editorUI)
            editor->m_editorUI->setVisible(!editor->m_editorUI->isVisible());break;
        case 62:geode::createQuickPopup("Clear recording","Clear the current in-memory replay?","Cancel","Clear",[](auto*,bool ok){
            if(ok){auto& r=Replay::get();r.stop();r.events.clear();}
        });return;
        case 63:{
            auto target=Replay::get().path();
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
        case 86:c.smartMode=!c.smartMode;break;case 87:c.smartSpeed=!c.smartSpeed;break;
        case 88:c.smartSize=!c.smartSize;break;case 89:c.smartMirror=!c.smartMirror;break;
        case 56:FLAlertLayer::create("Pulse","Version 0.4.0  /  MIT License","Close")->show();break;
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
        search->defocus();m_mainLayer->stopAllActions();
        if(!Config::get().animMs) {finishClose();return;}
        m_mainLayer->runAction(CCSequence::create(CCMoveBy::create(Config::get().animMs/1000.f,{0,220*m_mainLayer->getScale()}),
            CCCallFunc::create(this,callfunc_selector(Console::finishClose)),nullptr));
    }
    static Console* make() {
        auto p=new Console;
        if(!p->init(450,220)) { delete p; return nullptr; }
        p->autorelease();
        auto win=CCDirector::get()->getWinSize();
        p->m_mainLayer->setScale(std::min({1.f,(win.width-12)/450.f,(win.height-12)/220.f})); p->setID("pulse-console"); p->m_bgSprite->setVisible(false);p->setOpacity(0);p->m_closeBtn->setVisible(false);
        p->search=TextInput::create(152,"Search page");
        p->search->setScale(.62f);p->search->setPosition({115,204});
        p->search->setCallback([p](std::string const& v){p->query=lower(v);p->highlight();});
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
        if(!panel && (k==KEY_Q || k==KEY_E)) {
            static bool handled[2]{};
            auto& keyHandled=handled[k==KEY_E];
            if(!down && keyHandled) {keyHandled=false;return true;}
            if(down && !repeat) keyHandled=switchStart(PlayLayer::get(),k==KEY_Q?-1:1);
            if(down && keyHandled) return true;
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
