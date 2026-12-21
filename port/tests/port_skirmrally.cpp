#include "skirm_idle_native.h"
#include "skirmrally_fixture.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/CommandNavigation.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UnitMotion.h"

namespace skirmrally {
using namespace aibrain64;

struct Native : skirmidle::Native,IAiCommandDispatch {
    AiMarkerUtility markers{&sim};
    STIMap map{128,128};
    CUnitCommandQueue primary{&units[0]};
    CUnitMotion motion{units[0]};
    CCommandDB commands{&sim};
    U wakes=0;
    void Wake() override { ++wakes; }
    explicit Native(Trial t) : skirmidle::Native(t) {
        sim.mMap=&map;sim.mGraphs=&markers;sim.mCommandManager=&commands;
        army.mVariable.mUnknown10C=true;
        auto& u=units[0];
        u.mVariable.mTransform28.position={t.X(),5000,t.Z()};
        u.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(t.Capable() ? ~0u:0);
        u.mUnitMotion=t.Moving() ? &motion:nullptr;
        u.mCommandQueue=&primary;
        u.mDispatch=this;
        base.mPosition={12,-5,12};
        base.mState->mEngineers->mItems.clear();
        Check(db.Index(u));
        t.Put([&](float x,float y,float z){ markers.Add(MARKERTYPE_RallyPoint,{x,y,z},"rally"); });
    }
    ~Native() {
        db.Unindex(units[0]);
        units[0].mUnitMotion=nullptr;
        units[0].mCommandQueue=nullptr;
        units[0].mDispatch=nullptr;
    }
    void Run() {
        NotifyCommandIdle(units[0]);
        auto size=primary.mCommands.size();
        Value(wakes);Value(U(size));Value(U(commands.mCommands.size()));
        Check(size<=1);
        if (size) {
            auto* command=primary.Front();
            auto& v=command->mVariable;
            auto& t=v.mTarget;
            Value(v.mType);Value(t.mType);Value(t.mEntity.value);
            Value(Bits(t.mPosition.x));Value(Bits(t.mPosition.y));Value(Bits(t.mPosition.z));
            primary.Clear();
            delete command;
        }
        Check(commands.mCommands.empty());
    }
};
} // namespace skirmrally

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::MARKER_RegisterReflection();
    return skirmrally::Cases<skirmrally::Native>(argc,argv);
}
