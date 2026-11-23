#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <set>
#include <utility>
namespace pulse {
// Identity only: obstacle/player pointers are never dereferenced by the tracker.
struct RunStats {
    using Contact=std::pair<std::uintptr_t,std::uintptr_t>;
    std::set<Contact> previous, current;
    unsigned deaths=0;
    double totalTime=0, collisionTime=0;
    float first=0,last=0;
    std::array<float,6> history{};
    bool hit(Contact id,float percent) {
        if (!current.insert(id).second || previous.contains(id)) return false;
        if (!deaths) first=percent;
        if (deaths<history.size()) history[deaths]=percent;
        ++deaths;
        last=percent;
        return true;
    }
    void finishSample(double dt) {
        if(dt>0) {
            totalTime+=dt;
            if(!current.empty()) collisionTime+=dt;
        }
        previous.swap(current);
        current.clear();
    }
    double accuracy() const {
        return totalTime>0 ? std::clamp(100.*(totalTime-collisionTime)/totalTime,0.,100.) : 100.;
    }
};
}
