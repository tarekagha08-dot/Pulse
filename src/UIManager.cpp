#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <Geode/ui/Popup.hpp>
#include <cmath>
#include "Config.hpp"
#include "Practice.hpp"
using namespace geode::prelude;
using pulse::Config;
namespace {
using namespace pulse;
constexpr char const* keys[]={"Unbound","F6","F7","F8"};
constexpr ccColor3B teal{90,224,215}, pale{221,230,239}, muted{151,171,193};
class Console final : public Popup {
    CCNode* content=nullptr;
    CCMenu* buttons=nullptr;
    bool hudPage=false,closing=false;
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
        caption(face,name,4,7.5f,.30f,active?teal:pale,width-8);
        auto item=CCMenuItemSpriteExtra::create(face,this,menu_selector(Console::action));
        item->setTag(tag); item->setPosition({x+width/2,y}); buttons->addChild(item);
    }
    void card(int col,char const* title) {
        float x=9+col*146;
        panel(content,x,11,140,176,{.09f,.115f,.15f,1});
        panel(content,x,165,140,22,{.12f,.175f,.22f,1});
        caption(content,title,x+6,176,.40f,teal,127);
    }
    void row(int col,int index,char const* name,int tag,bool enabled) {
        button(std::string(enabled?"[+]  ":"[-]  ")+name,13+146*col,153-18*index,132,tag,enabled);
    }
    void range(int col,float y,char const* name,int& val,int lo,int hi) {
        float x=15+col*146;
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
    }
    void render() {
        ranges.clear(); content->removeAllChildrenWithCleanup(true);
        buttons=CCMenu::create(); buttons->setPosition({0,0}); content->addChild(buttons,3);
        caption(content,"PULSE",11,204,.52f,teal,80);
        button("Tool desk",244,203,86,1,!hudPage);
        button("HUD studio",334,203,102,2,hudPage);
        auto& c=Config::get();
        if(!hudPage) {
            card(0,"Run tools"); card(1,"Visual effects"); card(2,"Discord + setup");
            row(0,0,"Noclip",11,c.noclip);
            range(0,133,"Game speed (%)",c.speed,25,200);
            button("Next start position",13,94,132,18);
            button("Practice music sync",13,76,132,19);
            button("Restart attempt",13,58,132,30);
            button("Practice / normal mode",13,40,132,31);
            button("Normal speed (100%)",13,22,132,32);
            row(1,0,"Live hitboxes",13,c.live); row(1,1,"Collision outlines",12,c.contact);
            row(1,2,"Actual death outlines",14,c.death); row(1,3,"Suppress shake",21,c.quietShake);
            row(1,4,"Hide death effect",22,c.quietDeath); row(1,5,"Hide spawn effect",23,c.quietSpawn);
            row(1,6,"Hide spider dash",24,c.quietSpider);
            range(1,32,"Flash time (ms)",c.duration,200,500);
            row(2,0,"Auto-deafen",15,c.audio); row(2,1,"Auto-undeafen",16,c.restore);
            range(2,113,"Deafen at (%)",c.threshold,1,100);
            caption(content,"Discord bind: F10",305,75,.28f,muted,129);
            button(std::string("Noclip key: ")+keys[c.key],305,54,132,17);
            button("Reset settings",305,27,132,20);
        } else {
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
        }
    }
    void action(CCObject* sender) {
        auto tag=static_cast<CCNode*>(sender)->getTag();
        auto& c=Config::get(); auto p=PlayLayer::get();
        if(tag==1 || tag==2) { hudPage=tag==2; render(); return; }
        if(tag>=200 && tag<200+Count) {
            auto& a=c.anchor[tag-200]; a=(a+1)%6;
        } else if(tag>=100 && tag<100+Count) {
            c.visible^=1<<(tag-100);
        } else switch(tag) {
        case 10:c.hud=!c.hud;break; case 11:c.noclip=!c.noclip;break;
        case 12:c.contact=!c.contact;break; case 13:c.live=!c.live;break;
        case 14:c.death=!c.death;break; case 15:c.audio=!c.audio;break;
        case 16:c.restore=!c.restore;break; case 17:c.key=(c.key+1)%4;break;
        case 18:pulse::nextStart(p);break;
        case 19:if(p && p->m_isPracticeMode) p->toggleMusicInPractice();break;
        case 20:c=Config{};break;
        case 21:c.quietShake=!c.quietShake;break; case 22:c.quietDeath=!c.quietDeath;break;
        case 23:c.quietSpawn=!c.quietSpawn;break; case 24:c.quietSpider=!c.quietSpider;break;
        case 30:if(p && !p->m_levelEndAnimationStarted) p->resetLevel();break;
        case 31:if(p && !p->m_levelEndAnimationStarted) p->togglePracticeMode(!p->m_isPracticeMode);break;
        case 32:c.speed=100;break;
        }
        c.save(); render();
    }
    void finishClose() { Popup::onClose(nullptr); }
public:
    void onClose(CCObject*) override {
        if(closing) return;
        closing=true; buttons->setEnabled(false);
        m_mainLayer->runAction(CCSequence::create(CCScaleTo::create(.09f,m_mainLayer->getScale()*.94f),
            CCCallFunc::create(this,callfunc_selector(Console::finishClose)),nullptr));
    }
    static Console* make() {
        auto p=new Console;
        if(!p->init(450,220)) { delete p; return nullptr; }
        p->autorelease();
        auto win=CCDirector::get()->getWinSize();
        p->m_mainLayer->setScale(std::min({1.f,(win.width-12)/450.f,(win.height-12)/220.f})); p->setID("pulse-console"); p->m_bgSprite->setColor({31,39,49});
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
