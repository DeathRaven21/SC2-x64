#include "../src/moho/CommandReflect.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/KoreReflection.h"
#include "../src/moho/Unit.h"
#include "../src/moho/ScriptState.h"
#include "blueprint_types.h"
#include "commandser_fixture.h"
extern "C" {
#include <lua.h>
}

namespace cmdser {
using namespace Moho;
using namespace gpg;
static RType* type;
using Entry=Listener<ECommandEvent>;
struct Node final : Entry { void OnEvent(ECommandEvent) override { std::abort(); } };
struct Native {
    Node listeners[3];
    ScriptState vm;
    Sim sim;
    Unit actors[count];
    Native() {
        sim.mLua=vm.Get();
        Check(!vm.Run(setup,"@fixture"));
        for (U j=0;j<count;++j) {
            actors[j].mConstant.mEntity.value=j+101;
            actors[j].mSim=&sim;
        }
    }
    static void Init() {
        COMMAND_RegisterReflection();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Node),RTYPE_Of<Entry>());
        type=bptest::Describe<CUnitCommand>();
        Check(type->mSerLoadConstruct && !type->mSerSaveConstructArgs);
    }
    static void Finish() { Check(!CUnitCommand::InstanceCount()); }
    void Save(FILE* file,const Sample& s) {
        CCommandDB db(&sim);
        sim.mCommandManager=&db;
        for (U i=0;i<s.Size();++i) {
            auto* c=new CUnitCommand;
            db.mCommands.emplace(s.Id(i),c);
            U seed=s.Seed(i);
            c->mSim=&sim;
            c->mConstant.mId=int(s.Id(i));
            c->mConstant.mData=s.Data(i);
            c->mConstant.mFormationId=int(seed^0xabcdef);
            c->mVariable.mType=EUnitCommandType(s.k%30);
            c->mVariable.mUnknown70=seed*17;
            c->mSequence=seed;
            c->mTarget.mType=seed%3;
            if (seed&1) c->mTarget.mEntity.Set(&actors[s.Actor(i,0)]);
            c->mTarget.mBone=int(seed+11);
            c->mTarget.mMobile=seed&2;
            if (seed&4) c->mUnit.Set(&actors[s.Actor(i,1)]);
            for (U j=0;j<s.Participants(i);++j) AttachCommand(*c,&actors[s.Actor(i,j)]);
            c->mUnknown120=seed&8;
            c->mUnknown121=seed&16;
            c->mUnknown148=true;
            c->mDirty=false;
            c->mUnknown14A=seed&32;
            c->mUnknown14B=seed&64;
            c->mUnknown14C=seed&128;
            if (seed&256) {
                lua_getglobal(vm.Get(),"payload");
                c->mData=LuaObject(vm.Get(),-1);
                lua_pop(vm.Get(),1);
            }
        }
        for (U j=0;j<s.k%4;++j) db.Find(s.Id((j+s.k)%s.Size()))->Subscribe(listeners[j]);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Kore::LuaArchive session(a,vm.Get());
        a.PreRegisterOwned(REF_MakeDynamic(&sim));
        for (auto& unit:actors) a.PreRegisterOwned(REF_MakeDynamic(&unit));
        for (auto& l:listeners) a.PreRegisterOwned(REF_MakeDynamic(static_cast<Entry*>(&l)));
        if (!s.Mode()) {
            for (U i=0;i<s.Size();++i) db.Find(s.Id(i))->Link(*db.Find(s.Id((i+1)%s.Size())));
            RRef owner{};
            a.WritePointer(REF_MakeDynamic(&db),kTrackOwned,&owner);
        } else {
            auto* c=db.Find(s.Id(0));
            if (s.Mode()==1) a.Write(type,c,nullptr);
            else type->mSerSave(&a,c,0,nullptr);
        }
    }
    void Load(FILE* file,const Sample& s) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Kore::LuaArchive session(a,vm.Get());
        a.PreRegister(REF_MakeDynamic(&sim));
        for (auto& unit:actors) a.PreRegister(REF_MakeDynamic(&unit));
        for (auto& l:listeners) a.PreRegister(REF_MakeDynamic(static_cast<Entry*>(&l)));
        std::unique_ptr<CCommandDB> db;
        if (!s.Mode()) {
            RRef owner{};
            auto* info=a.ReadPointer(&owner);
            Check(info && info->mType==RTYPE_Of<CCommandDB>());
            info->mState=kTrackOwned;
            db.reset(static_cast<CCommandDB*>(info->mObj));
        } else {
            db=std::make_unique<CCommandDB>(&sim);
            SerConstructResult result;
            type->mSerLoadConstruct(&a,2,nullptr,&result);
            Check(result.mState==kTrackUnowned && result.mLoadFields && result.mType==type);
            auto* c=static_cast<CUnitCommand*>(result.mObj);
            if (s.Mode()==1) a.Read(type,c,nullptr);
            else type->mSerLoad(&a,c,0,nullptr);
            Check(c->mConstant.mId==-1);
            db->mCommands.emplace(~0u,c);
        }
        Check(db->mSim==&sim && db->mCommands.size()==s.Size());
        sim.mCommandManager=db.get();
        U i=0;
        for (auto [id,c]:db->mCommands) {
            Check(c->mSim==&sim && c->mSequence==s.Seed(i) && c->mConstant.mData==s.Data(i));
            Show(id); Show(c->mSequence); Show(c->mConstant.mFormationId); Show(c->mVariable.mType);
            Show(c->mVariable.mUnknown70); Show(c->mTarget.mType); Show(c->mTarget.mBone);
            Show(c->mTarget.mMobile); Show(c->mUnknown120); Show(c->mUnknown121);
            Show(c->mUnknown148); Show(c->mDirty); Show(c->mUnknown14A); Show(c->mUnknown14B);
            Show(c->mUnknown14C); Show(c->mUnits.mMembers.size());
            for (auto* m:c->mUnits.mMembers) Show(m->mConstant.mEntity.value);
            auto* e=c->mTarget.mEntity.Get();
            auto* u=c->mUnit.Get();
            Show(e?e->mConstant.mEntity.value:0); Show(u?u->GetId().value:0);
            Show(c->mLinked.size());
            for (auto& link:c->mLinked) Show(link.Get()?U(link.Get()->mConstant.mId):0);
            Show(c->mData.State()!=nullptr);
            if (c->mData.State()) {
                Check(c->mData.Push());
                lua_setglobal(vm.Get(),"loaded");
                Check(!vm.Run(check,"@fixture"));
            }
            for (auto* l=c->First();l;l=c->Next(*l)) Show(U(static_cast<Node*>(l)-listeners));
            ++i;
        }
        for (U j=0;j<s.Size();++j) {
            Check(!db->mCommands.empty());
            RRef{db->mCommands.begin()->second,type}.Delete();
        }
        Check(db->mCommands.empty());
    }
};
} // namespace cmdser
int main(int argc,char** argv) {
    return cmdser::Cases<cmdser::Native>(argc>1?std::atoi(argv[1]):128,"commandser64.tmp");
}
