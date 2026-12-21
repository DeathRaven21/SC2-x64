#include "primitive_fixture.h"
#include "../src/moho/CollisionPrimitive.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntitySpatial.h"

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
    Entity entity;
    SpatialHit miss{155,nullptr,19};
    Check(!IntersectEntityPrimitive(entity,sphere,miss) && !miss.entity && miss.value==19);
    entity.mSpatial=std::make_unique<EntitySpatialState>();
    CColPrimitiveBase* objects[]{&sphere,&box};
    for (auto* object:objects) {
        const SpatialBoundsSource& source=*object;
        for (int phase=0;phase<2;++phase) {
            if (phase) {
                draw::Pose pose{{s.time,s.velocity0.x,s.velocity0.y,s.velocity0.z},s.start};
                object->SetOffset(s.velocity1);
                object->SetPose(pose);
            }
            if (object==&sphere) entity.mSpatial->collision=std::make_unique<DColPrimSphere>(sphere);
            else entity.mSpatial->collision=std::make_unique<DColPrimBox>(box);
            for (auto* target:objects) {
                SpatialHit result{155,nullptr,19};
                bool found=IntersectEntityPrimitive(entity,*target,result);
                Check(result.type==155 && result.entity==(found ? &entity:nullptr));
                Print(unsigned(found));
                Print(result.value);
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
                SpatialSegmentHit result{nullptr,{4,5,6},7};
                bool found=IntersectEntitySegment(entity,s.start,end,result);
                Check(result.entity==(found ? &entity:nullptr));
                Print(unsigned(found));
                Print(result.position);
                Print(result.distance);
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
