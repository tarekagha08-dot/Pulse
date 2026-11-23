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
    unsigned deaths=0, samples=0, damaged=0;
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
    void finishSample() {
        ++samples;
        if (!current.empty()) ++damaged;
        previous.swap(current);
        current.clear();
    }
    double accuracy() const {
        auto n=samples+!current.empty();
        return n ? 100.*(n-damaged-!current.empty())/n : 100.;
    }
};
}
