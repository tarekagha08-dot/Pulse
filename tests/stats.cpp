#include "../src/RunStats.hpp"
#include <cassert>
int main() {
    pulse::RunStats r;
    assert(r.accuracy()==100);
    r.finishSample(1.);
    assert(r.hit({1,2},10));
    assert(!r.hit({1,2},10));
    assert(r.accuracy()==100);
    r.finishSample(1.);
    assert(!r.hit({1,2},11));
    assert(r.hit({1,3},12));
    r.finishSample(1.);
    r.finishSample(1.);
    assert(r.hit({1,2},75));
    assert(r.deaths==3 && r.first==10 && r.last==75);
    r.finishSample(4.);
    assert(r.accuracy()==25);
    r={};
    assert(r.deaths==0 && r.accuracy()==100);
}
