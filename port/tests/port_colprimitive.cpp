#include "primitive_fixture.h"
#include "../src/moho/CollisionPrimitive.h"

namespace primitives {
using namespace Moho;
using Box=draw::Box3f;
void Test(Sample<Box> s,unsigned index) {
    // Almost tangent rays exercise the negative discriminant tolerance.
    if (index%64>=20 && index%64<=25) {
        s.sphere={{},1.f};
        s.start={-1.f,floats::FromBits(0x3f800000u+index%64-20),0};
        s.end={2,s.start.y,0};
    }
    DColPrimSphere sphere(s.sphere,s.velocity0);
    DColPrimBox box(s.box,s.velocity0);
    Print(*sphere.GetSphere());
    Print(draw::Enclose(s.sphere));
    CColPrimitiveBase* objects[]{&sphere,&box};
    for (auto* object:objects) {
        const SpatialBoundsSource& source=*object;
        for (int phase=0;phase<2;++phase) {
            if (phase) {
                draw::Pose pose{{s.time,s.velocity0.x,s.velocity0.y,s.velocity0.z},s.start};
                object->SetOffset(s.velocity1);
                object->SetPose(pose);
            }
            Print(source.Bounds());
            auto* a=object->GetSphere();
            auto* b=object->GetBox();
            Check(bool(a)==(object==&sphere) && bool(b)==(object==&box));
            if (a) Print(*a);
            if (b) Print(*b);
            Print(object->GetOffset());
            for (auto end:{s.end,s.sphere.center}) {
                CollisionHit hit{{4,5,6},7};
                Print(unsigned(object->IntersectSegment(s.start,end,hit)));
                Print(hit.position);
                Print(hit.distance);
            }
            for (auto* target:{&s.box,&s.other}) {
                float depth=19;
                Print(unsigned(object->IntersectBox(*target,depth)));
                Print(depth);
            }
            float depth=19;
            Print(unsigned(object->IntersectSphere(s.sphere,depth)));
            Print(depth);
            for (auto point:{s.start,s.end,s.sphere.center})
                Print(unsigned(object->Contains(point)));
        }
    }
}
} // namespace primitives

int main(int argc,char** argv) {
    return primitives::Run<primitives::Box>(argc,argv,primitives::Test);
}
