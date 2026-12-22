#include "navcellray_fixture.h"
#include "../src/moho/NavigationCellRay.h"

namespace navcellray {
using namespace Moho;
struct Native {
    static U Direction(const Trial& d,float* v) {
        SOCellPos a{d.a.x,d.a.z},b{d.b.x,d.b.z};
        auto dir=CellDirection(a,b);
        v[0]=dir.x;v[1]=dir.z;
        return CellDirectionIndex(a,b);
    }
    static U Turn(const Trial& d) { return TurnPathDirection(d.source,d.goal); }
    static void Init(const Trial& d,Ray& r) {
        NavigationCellRay ray;
        ray.flags=r.flags;
        ray.Initialize({d.x,d.z},{d.X,d.Z},d.width);
        r={{ray.start.x,ray.start.z},{ray.step.x,ray.step.z},{ray.end.x,ray.end.z},
            ray.first.x,ray.first.z,ray.delta.x,ray.delta.z,ray.flags};
    }
};
} // namespace navcellray
int main(int argc,char** argv) { return navcellray::Cases<navcellray::Native>(argc,argv); }
