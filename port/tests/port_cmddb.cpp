#include "../src/moho/CommandDB.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/STISnapshot.h"
#include "../src/moho/Unit.h"
#include "cmddb_fixture.h"
extern "C" {
#include <lua.h>
}

namespace commanddb {
using namespace Moho;
struct Native {
    ScriptState vm;
    Sim sim;
    Unit actors[participants];
    CCommandDB db{&sim};
    ScopedWeakPtr<CUnitCommand> entries[maxIssued];
    void Begin(U sequence) {
        CScriptObject::Register(vm.Get());
        sim.mLua=vm.Get();
        Check(!vm.Run(setup,"@fixture"));
        sim.mCommandManager=&db;
        sim.mCommandSequence=sequence;
        sim.mSync.Update(&sequence,4);
    }
    void Configure(U i,U id,bool flag) {
        actors[i].mConstant.mEntity.value=id;
        actors[i].mSim=&sim;
        Visible(i,flag);
    }
    void Visible(U i,bool visible) { actors[i].mVariable.mUnknown118=visible; }
    U Create(U i,U id,U link,U type,U n) {
        SUnitCommand value{EUnitCommandType(type)};
        value.mId=int(id);
        value.mUnknown04=int(link);
        if (n%2) value.mTarget={STITARGET_Position,{0xf0000000u},{float(n),-3.f,9.f}};
        if (n%3) {
            lua_getglobal(vm.Get(),"payload");
            value.mData=LuaObject(vm.Get(),-1);
            lua_pop(vm.Get(),1);
        }
        auto* c=db.Create(value);
        entries[i].Set(c);
        Check(c && c->mSim==&sim && db.Find(c->mConstant.mId)==c);
        Show(c->mSequence); Show(c->mConstant.mId); Show(c->mVariable.mType); Show(c->mTarget.mType);
        Show(c->Table().State()!=nullptr);
        SSTICommandConstantData copy;
        copy=c->mConstant;
        Check(copy.mId==c->mConstant.mId && copy.mData==c->mConstant.mData);
        SSTICommandConstantData saved(c->mConstant);
        Check(saved.mData==copy.mData);
        SSTICommandVariableData variable;
        variable=c->mVariable;
        Check(variable.mType==value.mType);
        return c->mConstant.mId;
    }
    void Change(U i,U j,bool add) {
        if (add) AttachCommand(*entries[i].Get(),&actors[j]);
        else DetachCommand(*entries[i].Get(),&actors[j]);
    }
    void Inspect(U count) {
        std::putchar('|');
        for (U i=0;i<count;++i) if (auto* c=entries[i].Get()) {
            Show(c->mConstant.mId);
            Show(c->mUnknown148); Show(c->mDirty);
            for (auto& link:c->mLinked) Show(link.Get()?U(link.Get()->mConstant.mId):~0u);
            std::putchar(';');
        }
    }
    void AssignUnit(U i,U j) { entries[i].Get()->mUnit.Set(&actors[j]); }
    void Erase(U i) { delete entries[i].Get(); Check(!entries[i].Get()); }
    void Update(bool force,bool output) {
        STISnapshotVectors frame;
        db.Update(force,frame);
        if (!output) {
            Check(frame.mNewCommands.empty() && frame.mCommands.empty() &&
                  frame.mHiddenCommandIds.empty() && frame.mRemovedCommandIds.empty());
            return;
        }
        std::putchar('/'); Show(U(db.mCommands.size()));
        auto copy=frame.mRemovedCommandIds;
        std::vector<int> ids;
        for (auto* src:{&frame.mHiddenCommandIds,&copy,&frame.mHiddenCommandIds}) {
            ids=*src;
            Check(ids==*src);
        }
        Show(U(frame.mNewCommands.size()));
        for (auto& item:frame.mNewCommands) {
            Show(item.mId); Show(item.mFormationId); Show(Bits(item.mScale)); Data(item.mData.data(),U(item.mData.size()));
        }
        Show(U(frame.mCommands.size()));
        for (auto& item:frame.mCommands) {
            Show(item.mId); Show(item.mData.mType); Show(item.mData.mTarget.mType); Show(U(item.mData.mEntities.size()));
            for (auto id:item.mData.mEntities) Show(id.value);
        }
        Show(U(frame.mHiddenCommandIds.size()));
        for (int id:frame.mHiddenCommandIds) Show(id);
        Show(U(frame.mRemovedCommandIds.size()));
        for (int id:frame.mRemovedCommandIds) { Show(id); Check(!db.Find(id)); }
    }
    void End() {
        U words[4]{};
        sim.mSync.Final(words);
        for (auto x:words) Show(x);
        Show(sim.mCommandSequence);
        Show(U(sim.mDestroyed.size()));
        for (auto* item:sim.mDestroyed) {
            Show(item->mConstant.mEntity.value);
            Check(item->mUnknown1A1);
        }
        Check(db.mCommands.empty());
        for (auto& ref:entries) Check(!ref.Get());
        Check(!CUnitCommand::InstanceCount());
    }
};

static void CheckGuards() {
    Sim sim;
    ScopedWeakPtr<CUnitCommand> ref;
    {
        CCommandDB db(&sim);
        SUnitCommand value;
        try { db.Create(value); std::abort(); } catch (const std::logic_error&) {}
        sim.mCommandManager=&db;
        value.mId=42;
        ref.Set(db.Create(value));
        try { db.Create(value); std::abort(); } catch (const std::logic_error&) {}
        { CUnitCommand blank; blank.mSim=&sim; blank.mConstant.mId=42; }
        Check(db.Find(42)==ref.Get() && db.mRemoved.empty());
    }
    Check(!ref.Get() && !sim.mCommandManager);
}
} // namespace commanddb

int main(int argc,char** argv) {
    commanddb::CheckGuards();
    return commanddb::Cases<commanddb::Native>(argc>1?std::atoi(argv[1]):256);
}
