#include "reconsync_fixture.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include "lua.h"
}

namespace reconsync {
using namespace Moho;
struct Native {
    ScriptState state;
    Sim sim;
    EntityDB db;
    Unit unit{&sim};
    CUnitMotion motion{unit};
    Entity parent;
    ReconBlip blip[n];
    std::shared_ptr<int> token=std::make_shared<int>(1);
    Native() {
        auto* L=state.Get();
        CScriptObject::Register(L);
        Check(!state.Run(setup,"@fixture"));
        sim.mEntities=&db;
        for (U i=0;i<n;++i) {
            auto& b=blip[i];
            b.mSim=&sim; b.mConstant.mEntity={ids[i]};
            b.mOffset={float(i),float(2*i),-float(i)};
            Check(db.Index(b));
            if (i>0 && i<4) {
                lua_getglobal(L,i==2?"current":i==1?"other1":"other3");
                Check(b.CScriptObject::Attach(LuaObject(L,-1)));
                lua_pop(L,1);
            }
        }
    }
    void Step(const Data& v) {
        auto& d=unit.mVariable;
        std::memcpy(&d.mTransform28,v.now,28);
        std::memcpy(&unit.mPendingCoords,v.pending,28);
        d.mUnknown60=v.scale; unit.mPendingScale=v.next;
        d.mLayer=ELayer(v.layer);
        d.mUnknown18=int(v.flags); d.mUnknown110=int(~v.flags);
        d.mUnknown114=v.flags&1;
        unit.mUnknown1A1=v.flags&2;
        unit.mParent.Set(v.flags&4?&parent:nullptr);
        unit.mUnitMotion=v.flags&8?&motion:nullptr;
        auto& a=unit.GetAttributes();
        a.mUnknownB4=v.flags&16;a.mUnknownB5=v.flags&32;a.mUnknownB6=v.flags&64;
        if (v.flags&128) d.mStrategicIcon={token,reinterpret_cast<CD3DFileBatchTexture*>(token.get())};
        else d.mStrategicIcon.reset();
        d.mOrnaments.resize(v.count);
        d.mUserAnimations.resize(v.count);
        d.mUVManipulators.resize(v.count,{});
        for (U j=0;j<v.count;++j) {
            d.mOrnaments[j].mId=v.flags+j;
            d.mUserAnimations[j].mId=v.flags-j;
            d.mUVManipulators[j].mUnknown18=v.flags^j;
        }
        for (U i=0;i<n;++i) blip[i].mSource.Set(v.flags>>(8+i)&1 ? nullptr:&unit);
        SyncReconBlips(sim);
        for (auto& b:blip) {
            auto& x=b.mVariable;
            floats::Print(x.mTransform28);floats::Print(x.mUnknown60);
            floats::Print(b.mPendingCoords);floats::Print(b.mPendingScale);
            WordOut(x.mLayer);WordOut(x.mUnknown18);WordOut(x.mUnknown110);
            Check(b.mAttachedMobile==b.mUnitVariable.mFlags68[2]);
            WordOut(x.mUnknown114); WordOut(b.mAttachedMobile); WordOut(b.mUnitVariable.mFlags68[10]);
            for (bool flag:b.mFlags754) WordOut(flag);
            WordOut(bool(x.mStrategicIcon));
            WordOut(U(x.mOrnaments.size()));
            Check(x.mUserAnimations.size()==x.mOrnaments.size() && x.mUVManipulators.size()==x.mOrnaments.size());
            for (auto& o:x.mOrnaments) WordOut(o.mId);
            for (auto& u:x.mUVManipulators) WordOut(u.mUnknown18);
            for (auto& anim:x.mUserAnimations) WordOut(anim.mId);
        }
        WordOut(U(token.use_count()));
        while (!sim.mDirty.Empty()) {
            auto* x=static_cast<Entity::DirtyLink*>(sim.mDirty.mNext);
            WordOut(x->entity->mConstant.mEntity.value);
            x->Unlink();
        }
    }
    void Results() {
        auto* L=state.Get();
        lua_getglobal(L,"result");
        std::puts(lua_tostring(L,-1));lua_pop(L,1);
    }
};
} // namespace reconsync
int main(int argc,char** argv) { return reconsync::Run<reconsync::Native>(argc,argv); }
