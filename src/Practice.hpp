#pragma once
#include <Geode/Geode.hpp>
#include <algorithm>
#include <vector>
namespace pulse {
void protectSession(PlayLayer*);
inline void nextStart(PlayLayer* p) {
    if(!p || !p->m_objects || p->m_levelEndAnimationStarted) return;
    std::vector<StartPosObject*> points;
    for(auto object:geode::cocos::CCArrayExt<GameObject*>(p->m_objects))
        if(auto start=geode::cast::typeinfo_cast<StartPosObject*>(object)) points.push_back(start);
    if(points.empty()) return;
    std::stable_sort(points.begin(),points.end(),[](auto a,auto b){ return a->getPositionX()<b->getPositionX(); });
    auto it=std::find(points.begin(),points.end(),p->m_startPosObject);
    auto next=it==points.end()?points.begin():std::next(it);
    protectSession(p);
    p->setStartPosObject(next==points.end()?nullptr:*next);
    p->resetLevel();
}
}
