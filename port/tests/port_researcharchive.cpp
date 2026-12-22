#include "researcharchive_fixture.h"
#include "research_archive.h"
#include <algorithm>
#include <windows.h>
extern "C" {
#include <lua.h>
}

namespace researcharchive {
using namespace research64;
using namespace gpg;
static RType *dbType,*cmdType;
using Entry=Listener<EResearchCommandEvent>;
struct Observer final : Entry { void OnEvent(EResearchCommandEvent) override { Require(false); } };
struct Native : Root {
    Observer listeners[3];
    static void Register() {
        RegisterRoot();
        RTYPE_Register(&typeid(Observer),RTYPE_Of<Entry>());
        dbType=bptest::Describe<CResearchCmdDB>();
        cmdType=bptest::Describe<CResearchCommand>();
        auto* ptr=RPointerType<CResearchCommand>::Get();
        Require(ptr==bptest::Describe<CResearchCommand*>());
        Require(dbType->mSerSaveConstructArgs && dbType->mSerLoadConstruct);
        Require(cmdType->mSerLoadConstruct && !cmdType->mSerSaveConstructArgs);
    }
    static void Finish() { Require(!CResearchCommand::InstanceCount()); }
    void Attach(CResearchCommand& c) {
        auto* L=vm.Get();
        Require(!vm.Run(table,"@fixture"));
        lua_getglobal(L,"current");
        Require(c.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        Require(!vm.Run(nameHolder,"@holder"));
    }
    static void Pointer(CResearchCommand* target,U index) {
        using Ptr=RPointerType<CResearchCommand>;
        auto* ptr=Ptr::Get();
        auto* iface=ptr->IsIndexed();
        Require(iface && iface==ptr->IsPointer());
        auto ref=Ptr::MakeRef(&target);
        auto obj=Ptr::ObjectRef(target);
        Require(ref.mType==ptr && ref.mObj==&target && obj.mType==cmdType && obj.mObj==target);
        auto elem=iface->SubscriptIndex(&target,0);
        Require(elem.mObj==target && elem.mType==cmdType && iface->GetCount(&target)==int(!!target));
        CheckText(ptr->GetLexical(ref),reinterpret_cast<std::uintptr_t>(target));
        TrackedPointerInfo tracked{target,cmdType,{},kTrackUnowned};
        CResearchCommand* copy=nullptr;
        iface->AssignPointer(&copy,&tracked);
        Require(copy==target);
        auto created=ptr->NewRef();
        Require(created.mType==ptr && created.mObj);
        created.Delete();
        RRef out{};
        reinterpret_cast<RRef* (*)(RRef*,RRef*)>(ptr->mFuncs[1])(&out,&ref);
        Require(out.mType==ptr && out.mObj!=&target && *Ptr::FromRef(out)==target);
        out.Delete();
        reinterpret_cast<RRef* (*)(RRef*,void*)>(ptr->mFuncs[3])(&out,&copy);
        Require(out.mType==ptr && out.mObj==&copy && copy==target);
        copy=nullptr;
        reinterpret_cast<RRef* (*)(RRef*,void*,RRef*)>(ptr->mFuncs[4])(&out,&copy,&ref);
        Require(copy==target && Ptr::FromRef(out)==&copy);
        const ResearchCmdId x{index*870733},y{index%3 ? x.value+1:x.value};
        const auto id=ResearchCmdId::Make(index,x.value);
        Require(id.value==((index<<24)|x.value));
        Require(id.Index()==(id.value&0xffffffu));
        Require((x<y)==(x.value<y.value));
        Require(id.Valid()==(id.value>>24!=0xff));
        Require((x==y)==(x.value==y.value));
        std::vector<ResearchCmdId> values{x,y,id},dest(values);
        std::swap(values[0],values[1]);
        Require(values[0]==y && values[1]==x);
        std::swap(values[1],values[0]);
        for (auto n:{0,1,3,2}) {
            dest.assign(values.begin(),values.begin()+n);
            Require(dest.size()==U(n) && std::equal(dest.begin(),dest.end(),values.begin()));
        }
        dest=values;
        Require(dest==values);
        std::copy(values.begin(),values.end(),dest.begin());
        Require(dest==values);
    }
    void Write(FILE* file,const Sample& s) {
        CResearchCmdDB db(&sim);
        sim.mResearchCommands=&db;
        CResearchCommand* first=nullptr;
        for (U i=0;i<s.Size();++i) {
            U seed=s.Seed(i);
            auto* c=new CResearchCommand;
            c->mSim=&sim;
            c->mConstant.mId.value=s.Id(i);
            c->mConstant.mWord4=seed;
            c->mConstant.mWord8=seed%6;
            c->mVariable.mUnknown00=int(seed%3);
            c->mVariable.mType=EResearchCommandType(seed%2);
            c->mVariable.mWord8=seed<<4;
            c->mArmy=seed&2 ? &army:nullptr;
            c->mPublished=true;
            c->mDirty=false;
            Require(db.mCommands.emplace(c->Id().value,c).second);
            if (!i) first=c;
            for (U k=0;k<s.Listeners(i);++k) c->Subscribe(listeners[k]);
        }
        Pointer(first,s.index);
        if (s.Live()) Attach(*first);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Kore::LuaArchive session(a,vm.Get());
        Bind(a);
        for (auto& l:listeners) a.PreRegisterOwned(REF_MakeDynamic(static_cast<Entry*>(&l)));
        RRef owner{};
        U mode=s.Mode();
        if (!mode) a.WritePointer(REF_MakeDynamic(&db),kTrackOwned,&owner);
        else if (mode==1) a.Write(dbType,&db,nullptr);
        else if (mode<6) {
            SerSaveConstructResult out;
            dbType->mSerSaveConstructArgs(&a,&db,0,nullptr,&out);
            Require(out.mState==kTrackUnowned && out.mSaveFields);
            dbType->mSerSave(&a,&db,0,nullptr);
        } else if (mode==6) a.Write(cmdType,first,nullptr);
        else cmdType->mSerSave(&a,first,0,nullptr);
        // Check the unowned reference before the duplicate owner below
        // resets the write archive's tracked identities.
        if (mode<6) a.WritePointer(REF_MakeDynamic(first),kTrackUnowned,&owner);
        if (mode<6 && first) Require(&WriteOwnedResearchCommand(a,first,&owner)==&a);
        Require(&WriteOwnedResearchCommand(a,nullptr,&owner)==&a);
        auto event=EResearchCommandEvent(s.Seed(1));
        a.Write(RTYPE_Of<EResearchCommandEvent>(),&event,nullptr);
        if (first) {
            a.Write(RTYPE_Of<SSTIResearchCommandConstantData>(),&first->mConstant,nullptr);
            a.Write(RTYPE_Of<SSTIResearchCommandVariableData>(),&first->mVariable,nullptr);
        }
        for (auto& l:listeners) l.Unsubscribe();
    }
    void Read(FILE* file,const Sample& s) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Kore::LuaArchive session(a,vm.Get());
        Bind(a);
        for (auto& l:listeners) a.PreRegister(REF_MakeDynamic(static_cast<Entry*>(&l)));
        RRef owner{};
        U mode=s.Mode();
        std::unique_ptr<CResearchCmdDB> db;
        if (!mode) {
            auto* entry=a.ReadPointer(&owner);
            Require(entry && entry->mType==dbType && entry->mState==kTrackUnowned);
            entry->mState=kTrackOwned;
            db.reset(static_cast<CResearchCmdDB*>(entry->mObj));
        } else if (mode==1) {
            db=std::make_unique<CResearchCmdDB>(&sim);
            a.Read(dbType,db.get(),nullptr);
        } else if (mode<6) {
            SerConstructResult out;
            dbType->mSerLoadConstruct(&a,0,nullptr,&out);
            Require(out.mType==dbType && out.mState==kTrackUnowned && out.mLoadFields);
            db.reset(static_cast<CResearchCmdDB*>(out.mObj));
            if (s.Released()) {
                db->mIds.mNextId=12;
                db->mIds.mReleased.Add(3);
            }
            dbType->mSerLoad(&a,db.get(),0,nullptr);
        } else {
            db=std::make_unique<CResearchCmdDB>(&sim);
            SerConstructResult out;
            cmdType->mSerLoadConstruct(&a,0,nullptr,&out);
            Require(out.mType==cmdType && out.mState==kTrackUnowned && out.mLoadFields);
            auto* c=static_cast<CResearchCommand*>(out.mObj);
            if (s.Live()) Attach(*c);
            if (mode==6) a.Read(cmdType,c,nullptr);
            else cmdType->mSerLoad(&a,c,0,nullptr);
            Require(c->Id().value==~0u);
            db->mCommands.emplace(~0u,c);
            if (s.Live()) {
                Require(c->Table().Push() && CScriptObject::Find(vm.Get(),-1)==c);
                lua_setglobal(vm.Get(),"loaded");
                Require(!vm.Run(checkTable,"@check"));
            }
        }
        Require(db->mSim==&sim && db->mCommands.size()==s.Size());
        sim.mResearchCommands=db.get();
        CResearchCommand* first=nullptr;
        U i=0;
        for (auto [id,c]:db->mCommands) {
            U seed=s.Seed(i);
            Require(c->mSim==&sim && id==c->Id().value);
            Require(c->mConstant.mWord4==seed && c->mArmy==(seed&2 ? &army:nullptr));
            if (!i) first=c;
            Show(id);Show(c->mConstant.mWord4);Show(c->mConstant.mWord8);
            Show(c->mVariable.mUnknown00);Show(c->Type());Show(c->mVariable.mWord8);
            Show(c->mPublished|(U(c->mDirty)<<8));
            auto* link=c->First();
            for (U j=0;j<s.Listeners(i);++j) {
                Require(link==listeners+j);
                link=c->Next(*link);
            }
            Require(!link);
            ++i;
        }
        if (mode<6) {
            auto* reference=a.ReadPointer(&owner);
            Require(reference->mObj==first && (!first || reference->mType==cmdType));
        }
        CResearchCommand* found=first;
        if (mode<6 && first) Require(&ReadOwnedResearchCommand(a,found,&owner)==&a && found==first);
        Require(&ReadOwnedResearchCommand(a,found,&owner)==&a && !found);
        EResearchCommandEvent event{};
        a.Read(RTYPE_Of<EResearchCommandEvent>(),&event,nullptr);
        Require(U(event)==s.Seed(1));
        if (first) {
            SSTIResearchCommandConstantData constant;
            SSTIResearchCommandVariableData variable;
            a.Read(RTYPE_Of<SSTIResearchCommandConstantData>(),&constant,nullptr);
            a.Read(RTYPE_Of<SSTIResearchCommandVariableData>(),&variable,nullptr);
            Require(constant.mId.value==~0u && constant.mWord4==first->mConstant.mWord4);
            Require(constant.mWord8==first->mConstant.mWord8);
            Require(variable.mUnknown00==first->mVariable.mUnknown00 && variable.mType==first->Type());
            Require(variable.mWord8==first->mVariable.mWord8);
        }
        for (auto& l:listeners) l.Unsubscribe();
        RRef{db.release(),dbType}.Delete();
    }
};
} // namespace researcharchive

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return researcharchive::Cases<researcharchive::Native>(
        argc>1 ? std::atoi(argv[1]):256,"researcharchive64.tmp");
}
