#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <Geode/ui/Popup.hpp>
#include <cmath>
#include "Config.hpp"
#include "Practice.hpp"
using namespace geode::prelude;
using pulse::Config;
namespace {
constexpr char const* pages[]={"Gameplay","Noclip","Visuals","Discord","Practice","Settings"};
constexpr char const* keys[]={"Unbound","F6","F7","F8"};
class Console final : public Popup {
    CCNode* content=nullptr;
    CCMenu* buttons=nullptr;
    CCLabelBMFont* readout=nullptr;
    Slider* slider=nullptr;
    int page=0;
    bool closing=false;
    CCLabelBMFont* label(std::string const& text,float x,float y,float scale,ccColor3B color) {
        auto l=CCLabelBMFont::create(text.c_str(),"bigFont.fnt");
        l->setScale(scale); l->setColor(color); l->setAnchorPoint({0,.5f});
        l->setPosition({x,y}); content->addChild(l); return l;
    }
    void button(std::string text,float x,float y,int tag,bool accent=false) {
        auto l=CCLabelBMFont::create(text.c_str(),"bigFont.fnt");
        l->setScale(.36f); l->setColor(accent?ccColor3B{90,224,235}:ccColor3B{188,202,215});
        auto b=CCMenuItemSpriteExtra::create(l,this,menu_selector(Console::action));
        b->setTag(tag); b->setAnchorPoint({0,.5f}); b->setPosition({x,y}); buttons->addChild(b);
    }
    void row(char const* name,int y,bool value,int tag) {
        label(name,122,y,.39f,{226,231,236});
        auto track=CCDrawNode::create();
        track->drawSegment({319.f,float(y)},{353.f,float(y)},7.f,value?ccColor4F{.07f,.29f,.32f,1}:ccColor4F{.17f,.20f,.24f,1});
        content->addChild(track);
        button(value?"ON":"OFF",325,y,tag,value);
    }
    void range(char const* name,int y,int value,int lo,int hi) {
        label(name,122,y,.36f,{185,198,210});
        readout=label(std::to_string(value),317,y,.38f,{90,224,235});
        slider=Slider::create(this,menu_selector(Console::slide),.68f);
        slider->setPosition({229,static_cast<float>(y-26)});
        slider->setValue(float(value-lo)/(hi-lo)); content->addChild(slider);
    }
    void slide(CCObject*) {
        auto& c=Config::get();
        int lo=page==0?25:page==2?200:1, hi=page==0?200:page==2?500:100;
        int value=static_cast<int>(std::lround(lo+(hi-lo)*slider->getValue()));
        (page==0?c.speed:page==2?c.duration:c.threshold)=value;
        readout->setString(std::to_string(value).c_str()); c.save();
    }
    void render() {
        content->removeAllChildrenWithCleanup(true);
        buttons=CCMenu::create();
        buttons->setPosition({0,0}); content->addChild(buttons,3);
        auto ink=CCDrawNode::create();
        ink->drawSegment({107,19},{107,193},.48f,{.32f,.50f,.56f,.5f});
        ink->drawSegment({9.f,158.f-24*page-5},{9.f,158.f-24*page+5},1.2f,{.3f,.9f,.93f,1});
        content->addChild(ink);
        readout=nullptr; slider=nullptr;
        label("PULSE",15,196,.68f,{91,231,236});
        for(int i=0;i<6;++i) button(pages[i],15,158-24*i,i,i==page);
        label(pages[page],122,194,.62f,{244,248,250});
        auto& c=Config::get();
        switch(page) {
        case 0:
            row("Run HUD",148,c.hud,10);
            range("Simulation speed (%)",109,c.speed,25,200);
            label("100 = normal speed",122,47,.31f,{157,175,191}); break;
        case 1:
            row("Prevent deaths",148,c.noclip,11);
            row("Collision outlines",111,c.contact,12);
            label("Assisted progress is withheld until exit.",122,59,.27f,{157,175,191}); break;
        case 2:
            row("Live hitboxes",154,c.live,13); row("Actual death outline",124,c.death,14);
            range("Outline duration (ms)",85,c.duration,200,500); break;
        case 3:
            row("Auto-deafen",154,c.audio,15); row("Restore on exit / death",124,c.restore,16);
            range("Trigger at (%)",87,c.threshold,1,100);
            label("Bind F10 to Toggle Deafen in Discord.",122,30,.28f,{157,175,191}); break;
        case 4:
            button("Next start position",122,151,18,true);
            button("Toggle practice music sync",122,110,19,true);
            label("Practice controls apply to the current level.",122,64,.27f,{157,175,191}); break;
        case 5:
            button(std::string("Noclip key   ")+keys[c.key],122,149,17,true);
            button("Reset settings",122,104,20);
            label("Tab opens and closes Pulse.",122,60,.32f,{157,175,191}); break;
        }
    }
    void action(CCObject* sender) {
        auto tag=static_cast<CCNode*>(sender)->getTag();
        if(tag<6) { page=tag; render(); return; }
        auto& c=Config::get();
        switch(tag) {
        case 10:c.hud=!c.hud;break; case 11:c.noclip=!c.noclip;break;
        case 12:c.contact=!c.contact;break; case 13:c.live=!c.live;break;
        case 14:c.death=!c.death;break; case 15:c.audio=!c.audio;break;
        case 16:c.restore=!c.restore;break; case 17:c.key=(c.key+1)%4;break;
        case 18:pulse::nextStart(PlayLayer::get());break;
        case 19:if(auto p=PlayLayer::get();p && p->m_isPracticeMode) p->toggleMusicInPractice();break;
        case 20:c=Config{};break;
        }
        c.save(); render();
    }
    void finishClose() { Popup::onClose(nullptr); }
public:
    void onClose(CCObject*) override {
        if(closing) return;
        closing=true; buttons->setEnabled(false);
        m_mainLayer->runAction(CCSequence::create(CCScaleTo::create(.09f,.94f),
            CCCallFunc::create(this,callfunc_selector(Console::finishClose)),nullptr));
    }
    static Console* make() {
        auto p=new Console;
        if(!p->init(380,216)) { delete p; return nullptr; }
        p->autorelease(); p->setID("pulse-console"); p->m_bgSprite->setColor({31,39,49});
        p->content=CCNode::create(); p->content->setPosition({0,0});
        p->m_mainLayer->addChild(p->content,2); p->render(); return p;
    }
};
}
class $modify(PulseKeyboard,CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes k,bool down,bool repeat,double stamp) {
        auto scene=CCDirector::get()->getRunningScene();
        if(scene && k==KEY_Tab) {
            if(down && !repeat) {
                if(auto panel=static_cast<Console*>(scene->getChildByID("pulse-console"))) panel->onClose(nullptr);
                else if(auto p=Console::make()) p->show();
            }
            return true;
        }
        auto& c=Config::get();
        if(PlayLayer::get() && c.key && k==static_cast<enumKeyCodes>(KEY_F6+c.key-1)) {
            if(down && !repeat) { c.noclip=!c.noclip; c.save(); }
            return true;
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(k,down,repeat,stamp);
    }
};
