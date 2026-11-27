#include "../src/RunStats.hpp"
#include <cassert>
int main() {
    pulse::RunStats r;
    assert(r.accuracy()==100);
    r.finishSample(1.);
    assert(r.hit({1,2},10));
    assert(!r.hit({1,2},10.5));
    assert(r.accuracy()==100);
    r.finishSample(1.);
    assert(!r.hit({1,2},11));
    assert(r.hit({1,3},12));
    r.finishSample(1.);
    r.finishSample(1.);
    assert(r.hit({1,2},75));
    assert(r.deaths == 3);
    assert((r.collisionIntervals == std::vector<pulse::CollisionInterval>{{10,12},{75,75}}));
    r.finishSample(4.);
    assert(r.accuracy()==25);
    for (int i = 0; i < 100; ++i) {
        r.finishSample(1.);
        assert(r.hit({1,static_cast<std::uintptr_t>(i + 100)}, 80. + i / 100.));
        r.finishSample(1.);
    }
    assert(r.deaths == 103);
    assert(r.collisionIntervals.size() == 102);
    assert((r.collisionIntervals.back() == pulse::CollisionInterval{80.99,80.99}));
    r={};
    assert(r.deaths == 0 && r.collisionIntervals.empty() && r.accuracy()==100);
}
