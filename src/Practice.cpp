#include "Practice.hpp"
#include "Config.hpp"
#include "Replay.hpp"
#include <Geode/ui/CCMenuItemExt.hpp>
using namespace geode::prelude;
namespace pulse {
namespace {
PlayLayer* owner=nullptr;
std::vector<StartPosObject*> result{nullptr};
bool sorted=false;
std::vector<StartPosObject*> const& starts(PlayLayer* p) {
    if(p!=owner) {owner=p;result={nullptr};sorted=false;}
    if(sorted) return result;
    if(p && p->m_objects) {
        for(auto o:CCArrayExt<GameObject*>(p->m_objects)) {
            if(o && o->m_isStartPos)
                if(auto start=typeinfo_cast<StartPosObject*>(o);start && start->m_startSettings && !start->m_startSettings->m_disableStartPos)
                    if(std::find(result.begin(),result.end(),start)==result.end()) result.push_back(start);
        }
    }
    std::stable_sort(result.begin()+1,result.end(),[](auto a,auto b){return a->getPositionX()<b->getPositionX();});
    sorted=true;
    return result;
}
int selection(PlayLayer* p,std::vector<StartPosObject*> const& positions) {
    auto it=std::find(positions.begin(),positions.end(),p->m_startPosObject);
    return it==positions.end()?0:static_cast<int>(it-positions.begin());
}
}
void collectStartPos(PlayLayer* p,GameObject* o) {
    if(!o || !o->m_isStartPos) return;
    auto start=typeinfo_cast<StartPosObject*>(o);
    if(!start || !start->m_startSettings || start->m_startSettings->m_disableStartPos) return;
    if(p!=owner) {owner=p;result={nullptr};}
    if(std::find(result.begin(),result.end(),start)==result.end()) result.push_back(start);
    sorted=false;
}
void clearStartPositions(PlayLayer* p) {
    if(owner==p) {owner=nullptr;result={nullptr};sorted=false;}
}
bool canSwitchStart(PlayLayer* p) {
    auto& c=Config::get();
    return p && c.startSwitcher && !p->m_isPaused && !p->m_levelEndAnimationStarted &&
        (!c.startNoPractice || !p->m_isPracticeMode) && Replay::get().active==Replay::Idle;
}
bool switchStart(PlayLayer* p,int direction) {
    if(!canSwitchStart(p)) return false;
    auto const& positions=starts(p);
    auto n=static_cast<int>(positions.size());
    if(n<2) return false;
    auto next=positions[(selection(p,positions)+direction+n)%n];
    protectSession(p);
    p->setStartPosObject(next);
    p->removeAllCheckpoints();
    p->resetLevel();
    return true;
}
StartState::StartState(LevelSettingsObject const& s)
    :mode(s.m_startMode),speed(s.m_startSpeed),mini(s.m_startMini),dual(s.m_startDual),
     mirror(s.m_mirrorMode),flipped(s.m_isFlipped) {}
void StartState::apply(LevelSettingsObject& s) const {
    s.m_startMode=mode;s.m_startSpeed=speed;s.m_startMini=mini;
    s.m_startDual=dual;s.m_mirrorMode=mirror;s.m_isFlipped=flipped;
}
StartState inferStart(PlayLayer* p,StartPosObject* start) {
    auto& c=Config::get();
    StartState original(*start->m_startSettings);
    if(!p->m_levelSettings || !p->m_objects) return original;
    StartState state(*p->m_levelSettings);
    std::vector<GameObject*> portals;
    for(auto o:CCArrayExt<GameObject*>(p->m_objects))
        if(o && o->getPositionX()<start->getPositionX()) portals.push_back(o);
    std::stable_sort(portals.begin(),portals.end(),[](auto a,auto b){return a->getPositionX()<b->getPositionX();});
    for(auto o:portals) {
        switch(o->m_objectID) {
            case 12:state.mode=0;break;
            case 13:state.mode=1;break;
            case 47:state.mode=2;break;
            case 111:state.mode=3;break;
            case 660:state.mode=4;break;
            case 745:state.mode=5;break;
            case 1331:state.mode=6;break;
            case 1933:state.mode=7;break;
            case 200:state.speed=Speed::Slow;break;
            case 201:state.speed=Speed::Normal;break;
            case 202:state.speed=Speed::Fast;break;
            case 203:state.speed=Speed::Faster;break;
            case 1334:state.speed=Speed::Fastest;break;
            case 99:state.mini=false;break;
            case 101:state.mini=true;break;
            case 286:state.dual=true;break;
            case 287:state.dual=false;break;
            case 45:state.mirror=true;break;
            case 46:state.mirror=false;break;
            case 10:state.flipped=false;break;
            case 11:state.flipped=true;break;
        }
    }
    if(!c.smartMode) state.mode=original.mode;
    if(!c.smartSpeed) state.speed=original.speed;
    if(!c.smartSize) state.mini=original.mini;
    if(!c.smartMirror) state.mirror=original.mirror;
    return state;
}
void refreshStartControls(PlayLayer* p,CCNode* parent) {
    auto menu=static_cast<CCMenu*>(parent->getChildByID("pulse-startpos"));
    if(!canSwitchStart(p) || !Config::get().startArrows) {
        if(menu) menu->setVisible(false);
        return;
    }
    auto const& positions=starts(p);
    if(positions.size()<2) {if(menu) menu->setVisible(false);return;}
    if(!menu) {
        menu=CCMenu::create(); menu->setID("pulse-startpos");parent->addChild(menu,501);
        for(int direction:{-1,1}) {
            auto face=CCLabelBMFont::create(direction<0?"<":">","bigFont.fnt");
            auto button=CCMenuItemExt::createSpriteExtra(face,[p,direction](auto*){if(PlayLayer::get()==p) switchStart(p,direction);});
            button->setPosition({40.f*direction,0});menu->addChild(button);
        }
        auto label=CCLabelBMFont::create("","bigFont.fnt");
        label->setID("index");label->setScale(.65f);menu->addChild(label);
    }
    auto label=static_cast<CCLabelBMFont*>(menu->getChildByID("index"));
    auto index=selection(p,positions);
    label->setString(fmt::format("{} / {}",index,positions.size()-1).c_str());
    auto size=CCDirector::get()->getWinSize();
    menu->setScale(Config::get().startScale/200.f);
    menu->setPosition({size.width*.5f,17}); menu->setVisible(true);
}
}
