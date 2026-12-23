#pragma once
#include "entityser_fixture.h"
#include <algorithm>

namespace platformpair {
using namespace entityser;

// A factory holding its product on a raised deck. The x,z bounds, unit
// positions and plateau height are from the C04 checkpoint at tick 170.
// The level terrain and rectangular top intentionally omit the ramps,
// terrain edges, other structures, obstacles and the campaign task tree.
constexpr float base=123.234375f;
constexpr unsigned factoryId=2097153,productId=2097177;
constexpr float deck[]{-4.7f,-4.75f,1.3f, 4.7f,-4.75f,1.3f, -4.7f,6,1.3f, 4.7f,6,1.3f};

struct Case {
    bool productFirst,hadLink,overlap,withPlatform,attachedMotion;
    float x=527,z;
    explicit Case(U i):productFirst(i&1),hadLink(!(i&2)),overlap(!(i&4)),withPlatform(!(i&8)),
                       attachedMotion(i&16),z(overlap?476.75473f:498.75473f) {}
    unsigned Root(U i) const { return i^unsigned(productFirst); }
};

// Install only after the two archived roots have been read. The grounded
// release can now report the real motion transition to its unit script.
constexpr const char* observer=R"lua(
    product = { calls=0, OnMotionStateChange=function(self, current, previous)
        self.calls=self.calls+1
        self.current=current
        self.previous=previous
    end }
)lua";
inline const char* VerifyEvent(bool attached) {
    return attached ? "assert(product.calls==1 and product.previous=='Attached' and product.current=='None')"
                    : "assert(product.calls==0)";
}
inline void Report(U i,bool link,bool detachedLink,float y,bool finalLink) {
    // Both roots are owned, so each must still refer to the same two
    // objects. A nested product can refresh before its factory inserts
    // the deck. A serialized weak owner alone does not determine the result.
    Case d(i);
    bool expected=d.productFirst && d.overlap && d.withPlatform;
    Check(link==expected && detachedLink==link && finalLink==link);
    Check(y==(expected?124.534378f:base));
    std::printf("case %u link %u detach %u height %.9g final %u\n",
                i,unsigned(link),unsigned(detachedLink),y,unsigned(finalLink));
}
} // namespace platformpair
