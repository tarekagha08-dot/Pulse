#pragma once
#include <algorithm>
#include <cstdint>
#include <set>
#include <utility>
#include <vector>
namespace pulse {
struct CollisionInterval {
    double start;
    double end;
    bool operator==(CollisionInterval const&) const = default;
};

// Identity only: obstacle/player pointers are never dereferenced by the tracker.
struct RunStats {
    using Contact=std::pair<std::uintptr_t,std::uintptr_t>;
    std::set<Contact> previous, current;
    double totalTime=0, collisionTime=0;
    std::size_t deaths = 0;
    std::vector<CollisionInterval> collisionIntervals;
    bool hit(Contact id, double location) {
        if (previous.empty() && current.empty()) {
            collisionIntervals.push_back({location, location});
        } else {
            collisionIntervals.back().end = location;
        }
        bool newDeath = current.insert(id).second && !previous.contains(id);
        deaths += newDeath;
        return newDeath;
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
