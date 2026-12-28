#include "../src/touch_tracker.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <set>

using namespace mcpe;
static void check(const TouchFrame &f, int action, int n) {
    assert(f.action == action);
    assert((int)f.points.size() == n);
    std::set<int> ids;
    for (auto &p:f.points) {
        assert(p.id>=0 && p.id<32);
        assert(ids.insert(p.id).second);
    }
}
static void testTwoFingerAndReverse() {
    TouchTracker t; TouchFrame f;
    assert(t.down(101,10,20,f)); check(f,kDown,1); assert(f.points[0].id==0);
    assert(t.down(202,30,40,f)); check(f,kPointerDown|(1<<8),2);
    assert(f.points[0].source==101 && f.points[1].source==202);
    assert(f.points[0].id==0 && f.points[1].id==1);
    assert(t.move(101,11,22,f)); check(f,kMove,2);
    assert(f.points[0].x==11 && f.points[0].y==22 && f.points[1].x==30);
    assert(t.move(202,35,45,f)); check(f,kMove,2);
    assert(f.points[0].x==11 && f.points[1].x==35 && f.points[1].y==45);
    assert(t.up(202,35,45,f)); check(f,kPointerUp|(1<<8),2);
    assert(t.active().size()==1 && t.active()[0].source==101);
    assert(t.up(101,11,22,f)); check(f,kUp,1);
    assert(t.active().empty());

    assert(t.down(999,0,0,f)); check(f,kDown,1);
    assert(t.down(888,2,3,f)); check(f,kPointerDown|(1<<8),2);
    assert(t.up(999,0,0,f)); check(f,kPointerUp,2); // first index = 0
    assert(f.points[0].source==999 && f.points[1].source==888);
    assert(t.move(888,5,6,f)); check(f,kMove,1);
    assert(f.points[0].source==888 && f.points[0].x==5);
    assert(t.up(888,5,6,f)); check(f,kUp,1);
}
static void testThirdAndReuse() {
    TouchTracker t; TouchFrame f;
    assert(t.down(1,1,1,f)); assert(f.points[0].id==0);
    assert(t.down(2,2,2,f)); assert(f.points[1].id==1);
    assert(t.down(3,3,3,f)); check(f,kPointerDown|(2<<8),3); assert(f.points[2].id==2);
    assert(t.up(2,2,2,f)); check(f,kPointerUp|(1<<8),3);
    assert(t.down(4,4,4,f)); check(f,kPointerDown|(2<<8),3);
    assert(f.points[2].id==1); // Reused freed Android pointer ID, preserving others
    assert(t.up(1,1,1,f)); check(f,kPointerUp,3);
    assert(t.up(3,3,3,f)); check(f,kPointerUp,2);
    assert(t.up(4,4,4,f)); check(f,kUp,1);
}
static void testBoundsAndInvalidEvents() {
    TouchTracker t; TouchFrame f;
    assert(!t.move(404,1,1,f));
    assert(!t.up(404,1,1,f));
    assert(!t.cancel(f));
    for(int i=0;i<kMaxPointers;++i) {
        assert(t.down(i, float(i), float(i+1),f));
        check(f,i==0?kDown:kPointerDown|(i<<8),i+1);
    }
    assert(!t.down(55,55,55,f));
    assert(t.active().size()==kMaxPointers);
    assert(!t.down(0,50,50,f)); // Duplicate DOWN cannot break tracking
    assert(t.active().size()==kMaxPointers);
    assert(t.cancel(f)); check(f,kCancel,kMaxPointers);
    assert(t.active().empty());
    assert(!t.cancel(f));
    assert(t.down(77,77,77,f)); check(f,kDown,1);
    assert(t.up(77,77,77,f)); check(f,kUp,1);
}
static void testLargeIdsAndScaledCoordinates() {
    TouchTracker t; TouchFrame f;
    const int64_t large1=0x1234567810000001LL;
    const int64_t large2=0x2234567810000001LL;
    assert(t.down(large1,100.25,200.5,f));
    assert(t.down(large2,1000.75,1500.25,f));
    check(f,kPointerDown|(1<<8),2);
    assert(f.points[0].source!=f.points[1].source);
    assert(t.move(large2,800.5,1000.25,f));
    check(f,kMove,2); assert(f.points[1].x==800.5f && f.points[1].y==1000.25f);
    assert(t.up(large1,100.25,200.5,f));check(f,kPointerUp,2);
    assert(t.up(large2,800.5,1000.25,f));check(f,kUp,1);
}
int main() {
    testTwoFingerAndReverse();
    testThirdAndReuse();
    testBoundsAndInvalidEvents();
    testLargeIdsAndScaledCoordinates();
    std::cout << "PASS: 2-finger ordering, reverse release, 3-finger IDs, 8-pointer cap, cancel, ID reuse, coords\n";
}
