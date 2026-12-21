#include "entityhull_fixture.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntityHull.h"
#include "../src/moho/EntitySpatial.h"

namespace hull {
using namespace Moho;
struct Native {
    Entity e;
    EntityHull v;
    void Print() { Show(U(v.size()),U(v.capacity()),v.mStart==v.mOriginal,v.mStart); }
    void Resize(U n,Sample fill) {
        gpg::Sphere value;
        static_assert(sizeof(value)==sizeof(fill));
        std::memcpy(&value,&fill,sizeof value);
        v.resize(n,value);
    }
    void Write(U pos,Sample sample) { std::memcpy(v.mStart+pos,&sample,16); }
    void Reserve(U n) { v.reserve(n); }
    void Insert(U pos,U from,U count) {
        auto* p=v.mStart;
        v.GrowInsert(v.capacity()+count+1,p+pos,p+from,p+from+count);
    }
    void Erase(U first,U last) {
        Check(v.EraseRange(v.mStart+first,v.mStart+last)==v.mStart+first);
    }
    void Reset() { v.ResetStorage(); }
    void SampleHull(U kind,const Shape& shape) {
        e.mSpatial=std::make_unique<EntitySpatialState>();
        gpg::Vector3 offset{shape.offset[0],shape.offset[1],shape.offset[2]};
        gpg::Vector3 extent{shape.extent[0],shape.extent[1],shape.extent[2]};
        if (kind==1) {
            draw::Box3f box{{},{{1,0,0},{0,1,0},{0,0,1}},extent};
            e.mSpatial->collision=std::make_unique<DColPrimBox>(box,offset);
        } else if (kind==2) {
            e.mSpatial->collision=std::make_unique<DColPrimSphere>(gpg::Sphere{{},extent.x},offset);
        }
        v.Sample(e);
    }
};
} // namespace hull
int main(int argc,char** argv) { return hull::Run<hull::Native>(argc,argv); }
