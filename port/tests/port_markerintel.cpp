#include "freshscript.h"
#include "markerintel_fixture.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/EntityIntel.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/EntityMarkerLua.h"
#include "../src/moho/EntitySensorLua.h"
#include "../src/moho/EntitySpatial.h"

namespace markerintel {
using namespace Moho;
struct Bindings {
    EntityLuaBindings entity;
    EntityMarkerBindings markers;
    EntitySensorBindings sensors;
    explicit Bindings(LuaInitGroups& g):entity(g),markers(g),sensors(g) {}
};
static void Play(Sim& sim,const Trial& d) {
    freshscript::Probe(sim.mLua,d.create);
    auto* marker=sim.mEntities->Find(EntId{0x50000000u});
    auto* blank=sim.mEntities->Find(EntId{0x50000001u});
    Verify(marker && blank);
    marker->mVariable.mTransform28.position={d.x,4.5f,d.z};
    marker->mDirty.Unlink();blank->mDirty.Unlink();
    freshscript::Probe(sim.mLua,d.probe);
    Show(sim.mDirty.mPrev==&marker->mDirty);
    for (auto id:{0x50000000u,0x50000001u}) {
        auto* e=sim.mEntities->Find(EntId{id});
        Verify(e && e->mSpatial);
        auto* intel=e->mSpatial->intel;
        Show(bool(intel));
        if (!intel) continue;
        Verify(e->mSpatial->restoredIntel.get()==intel);
        for (auto word:e->mVariable.mAttributes.mWords) Show(word);
        for (unsigned i=1;i<=8;++i) {
            auto* h=intel->mSensors[i].get();
            Show(bool(h));
            if (!h) continue;
            Show(Bits(h->mCenter.x));Show(Bits(h->mCenter.y));Show(Bits(h->mCenter.z));
            Show(h->mRadius);Show(h->mTick);Show(h->mActive);
        }
        for (auto flag:intel->mFlags) { Show(flag.available);Show(flag.enabled); }
    }
}
} // namespace markerintel

int main(int argc,char** argv) {
    return freshscript::Cases<markerintel::Trial,markerintel::Bindings>(argc,argv,markerintel::Play);
}
