#include "freshscript.h"
#include "../src/moho/MapObjectLua.h"
#include "../src/moho/SimResources.h"
#include "../src/moho/DecalBuffer.h"
#include "../src/moho/SimulationControl.h"
#include "../src/moho/Prop.h"
#include "mapobjectlua_fixture.h"

namespace mapobjectlua {
using namespace Moho;
static void Play(Sim& sim,const Trial& d) {
    sim.mTick=int(d.id*5);
    freshscript::Probe(sim.mLua,d.probe);
    // The compact x86 loader cannot unwind a Lua argument error here.
    // Check the two original error strings on the native stack separately.
    freshscript::Probe(sim.mLua,R"lua(
local destroy=moho.CDecalHandle.Destroy
for _,bad in ipairs({{},actor}) do
    local ok,message=pcall(destroy,bad)
    assert(not ok)
    local expected=bad==actor and 'Incorrect type of game object' or 'Expected a game object'
    assert(string.find(message,expected,1,true))
end
)lua");
    for (U i=0;i<2;++i) {
        auto* p=sim.mEntities->Find(EntId{0x2ff00000+i});
        Verify(p && p->AsProp() && !p->mArmy);
        Show(p->mConstant.mUnknown0C);
        U pose[7];
        std::memcpy(pose,&p->mVariable.mTransform28,sizeof pose);
        for (auto word:pose) Show(word);
    }
    auto& deposits=sim.mResources->Deposits();
    Verify(deposits.size()==1);
    auto& a=deposits.front();
    for (int v:{a.area.x0,a.area.y0,a.area.x1,a.area.y1,int(a.type)}) Show(v);
    auto& head=SIM_Control(sim).decals->mHandles;
    U count=0;
    for (auto* node=head.mNext;node!=&head;node=node->mNext) {
        auto* item=static_cast<CDecalHandle*>(node);
        auto& info=item->mInfo;
        for (auto v:{info.mPosition,info.mSize,info.mRotation}) {
            Show(Bits(v.x));Show(Bits(v.y));Show(Bits(v.z));
        }
        for (auto& text:info.mTextures) Name(text.c_str());
        Show(info.mLimitedVisibility);Show(Bits(info.mLodParam));Show(info.mExpires);
        Name(info.mType.c_str());Show(info.mId);Show(info.mArmy);Show(info.mSortOrder);
        Show(item->mVisible);Show(item->mCreatedAt);
        ++count;
    }
    Verify(count==(d.id%3 ? 4u:6u));
}
} // namespace mapobjectlua

int main(int argc,char** argv) {
    return freshscript::Cases<mapobjectlua::Trial,Moho::MapObjectLuaBindings>(argc,argv,mapobjectlua::Play);
}
