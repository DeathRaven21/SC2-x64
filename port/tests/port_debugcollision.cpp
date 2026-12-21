#include "../src/moho/DebugCollision.h"
#include "../src/moho/DebugDraw.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/Sim.h"
#include "blueprint_types.h"
#include "debugcollision_fixture.h"

namespace debugcollision {
using namespace Moho;
struct Native {
    Sim sim;
    Entity objects[count];
    EntityDB db;
    static void Init() {
        RegisterCollisionOverlay();
        using T=RDebugCollision;
        auto* t=static_cast<RDebugOverlayClass*>(bptest::Describe<T>());
        bptest::CheckObject(t,gpg::RTYPE_Of<RDebugOverlayClass>());
        bptest::Constructors<T>();
        auto ref=gpg::REF_MakeDynamic(static_cast<T*>(nullptr));
        Check(!ref.mObj && ref.mType==t);
        auto place=reinterpret_cast<gpg::RRef*(*)(gpg::RRef*,void*)>(t->mFuncs[3]);
        Check(place(&ref,nullptr)==&ref && !ref.mObj && ref.mType==t);
        std::printf("%s|%s\n",t->Label(),t->Help());
    }
    explicit Native(U k) {
        sim.mEntities=&db;
        if (!k) return;
        for (U i=count;i--;) {
            Sample s(k,i);
            auto& e=objects[i];
            e.mConstant.mEntity.value=s.id;
            Check(db.Index(e));
            if (s.kind || (i&1)) e.mSpatial=std::make_unique<EntitySpatialState>();
            if (s.kind==1) {
                draw::Box3f box{s.center,{s.axis[0],s.axis[1],s.axis[2]},s.extent};
                e.mSpatial->collision=std::make_unique<DColPrimBox>(box,s.offset);
            } else if (s.kind==2) {
                gpg::Sphere sphere{s.center,s.extent.x};
                e.mSpatial->collision=std::make_unique<DColPrimSphere>(sphere,s.offset);
            }
        }
    }
    void Draw() {
        auto ref=gpg::RTYPE_Of<RDebugCollision>()->NewRef();
        auto* listener=static_cast<RDebugOverlay*>(gpg::REF_UpcastStatic(ref,gpg::RTYPE_Of<RDebugOverlay>()).mObj);
        Check(listener && listener->Empty());
        listener->BeatComplete(sim);
        ref.Delete();
        Check(sim.mPendingRequest && sim.mPendingRequest.use_count()==1);
        const auto& q=*sim.mPendingRequest;
        Print(q.lines.data(),U(q.lines.size()));
    }
    static void Finish() {}
};
} // namespace debugcollision
int main(int argc,char** argv) { return debugcollision::Run<debugcollision::Native>(argc,argv); }
