#include "research_db.h"
#include "researchdb_fixture.h"
#include <windows.h>
extern "C" {
#include "lua.h"
}

#include "researcharchive_fixture.h"

namespace researchdb {
using namespace research64;
static lua_State* vm;
static gpg::RType* commandType;

struct Observer : Listener<EResearchCommandEvent> {
    U index=0;
    void OnEvent(EResearchCommandEvent event) override {
        Show(index);Show(U(event));
        if (index==1) Unsubscribe();
    }
};
void Signal(CResearchCommand& command) {
    Observer observers[3];
    for (U i=0;i<3;++i) {
        observers[i].index=i;
        command.Subscribe(observers[i]);
    }
    for (int i=0;i<2;++i) command.NotifyListeners();
}

struct Native : World {
    ResearchCommandList lists[2];
    ResearchCmdId ids[maxEntries]{};
    Native() : World(vm) {}
    void Create(U j,U id,U army,U tech,U boost,U type) {
        SResearchCommand command(tech,boost);
        command.mId.value=id;
        command.mUnknown04=int(army);
        command.mType=EResearchCommandType(type);
        auto* c=db.Create(command);
        Check(c && c->mSim==&sim && c->Table().State());
        bptest::CheckObject(c,commandType);
        ids[j]=c->Id();
        Check(db.Find(ids[j])==c && U(c->Type())==type);
        Show(ids[j].value);
        if (!j) Signal(*c);
    }
    void Attach(U j,U army,int index) { db.Find(ids[j])->Attach(armies+army,lists[army],index); }
    void Change(U j,U x) {
        auto* c=db.Find(ids[j]);
        c->mVariable.mWord8=x;
        c->mDirty=true;
    }
    void Detach(U j,U army) { db.Find(ids[j])->Detach(lists[army]); }
    void InspectList(CResearchCommand& target) {
        ResearchCommandList links;
        target.Attach(armies,links,0);
        auto* type=gpg::RTYPE_Of<ResearchCommandList>();
        auto* weak=gpg::RTYPE_Of<WeakPtr<CResearchCommand>>();
        for (U n:{4u,1u,3u,7u,8u,6u,8u,2u,2u,1u,0u}) {
            type->IsIndexed()->SetCount(&links,n);
            Check(links.size()==n);
            bptest::Lexical(type,&links);
            Show(U(links.capacity()));
            for (U i=0;i<n;++i) {
                auto* link=&links[i];
                auto* want=i ? nullptr:&target;
                auto slot=type->IsIndexed()->SubscriptIndex(&links,int(i));
                Check(slot.mObj==link && slot.mType==weak);
                auto ref=gpg::REF_Make(link);
                Check(ref.mObj==link && ref.mType==weak);
                auto object=weak->IsIndexed()->SubscriptIndex(link,int(i));
                Check(object.mObj==want && object.mType==commandType);
                researcharchive::CheckText(weak->GetLexical(slot),reinterpret_cast<std::uintptr_t>(want));
                Show(weak->IsIndexed()->GetCount(link));
            }
        }
        target.Attach(armies,links,0);
        type->IsIndexed()->SetCount(&links,5);
        links.reserve(16);
        InsertWeak(links,1,2,links.front());
        InsertWeak(links,6,4,links.front());
        for (auto& link:links) Show(link.Get()==&target);
        links.clear();
        sim.mSync.Update(&target.mConstant.mId.value,4);
    }
    void Blank() {
        CResearchCommand blank;
        bptest::CheckObject(&blank,commandType);
        Show(blank.Id().value);Show(blank.mVariable.mUnknown00);
        Show(blank.Type());Show(blank.mVariable.mWord8);Show(blank.mArmy!=nullptr);
        Show(blank.mPublished|(U(blank.mDirty)<<8));
        blank.mSim=&sim;
        blank.mConstant.mId.value=0x40000000;
        db.mCommands.emplace(blank.Id().value,&blank);
        InspectList(blank);
    }
    void Drain() {
        for (auto& list:lists)
            while (!list.empty()) list.front().Get()->Detach(list);
    }
    void Cancel(U id) { db.Remove({id}); }
    void Status() {
        Show(CResearchCommand::InstanceCount());
        for (auto& list:lists) {
            Check(gpg::RTYPE_Of<ResearchCommandList>()->IsIndexed()->GetCount(&list)==int(list.size()));
            Show(U(list.size()));Show(U(list.capacity()));
            for (auto& link:list) {
                auto* c=link.Get();
                Check(gpg::RTYPE_Of<WeakPtr<CResearchCommand>>()->IsPointer()->GetCount(&link)==1);
                Show(c->Id().value);Show(c->mArmy==armies);Show(c->mPublished|(U(c->mDirty)<<8));
            }
        }
    }
    template<class T> static void Dump(const std::vector<T>& values) {
        static_assert(std::is_trivially_copyable_v<T> && sizeof(T)%4==0);
        Show(U(values.size()*sizeof(T)/4));Show(U(values.capacity()*sizeof(T)/4));
        for (const auto& v:values) {
            U words[sizeof(T)/4];
            std::memcpy(words,&v,sizeof v);
            for (auto word:words) Show(word);
        }
    }
    void Update(bool force,bool show=true) {
        STISnapshotVectors frame;
        db.Update(force,frame);
        if (!show) return;
        Show(U(db.mCommands.size()));
        Dump(frame.mNewResearch);
        Dump(frame.mResearch);
        Dump(frame.mHiddenResearchIds);
        Dump(frame.mRemovedResearchIds);
    }
    template<class T> void Inserts() {
        std::vector<T> values,other;
        for (U i=0;i<17;++i) {
            U key=ids[1].value+i*0x13af82cdu;
            auto pos=i%4==0 ? i : key%(i+1);
            U words[]{key,key^0x71ef42u,i%2,key>>7};
            static_assert(sizeof(T)<=sizeof(words) && std::is_trivially_copyable_v<T>);
            T value;
            std::memcpy(&value,words,sizeof value);
            if (i && i%3==1) value=values[key%i];
            if (values.size()==values.capacity())
                values.reserve(i+std::max(1u,i/2));
            values.insert(values.begin()+pos,value);
        }
        values.swap(other);
        Check(values.empty());
        Dump(other);
    }
    void End() {
        Inserts<SSTIResearchCommandConstantData>();
        Inserts<STIResearchUpdate>();
        Inserts<ResearchCmdId>();
        {
            CResearchCommand blank;
            Show(CResearchCommand::InstanceCount());
        }
        std::map<unsigned,CResearchCommand*> empty;
        for (U j=0;j<9;++j) Show(empty.emplace(ids[j%3].value,nullptr).second);
        Show(U(empty.size()));
        U digest[4]{};
        sim.mSync.Final(digest);
        for (U w:digest) Show(w);
        Show(lua_gettop(vm));
        Check(!CResearchCommand::InstanceCount() && db.mCommands.empty());
    }
};
} // namespace researchdb
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    using namespace Moho;
    ScriptState state;
    researchdb::vm=state.Get();
    CScriptObject::Register(state.Get());
    RESEARCH_RegisterList();
    gpg::SER_RunHelpers();
    bptest::Describe<EResearchCommandEvent>();
    bptest::Describe<Broadcaster<EResearchCommandEvent>>();
    researchdb::commandType=bptest::Describe<CResearchCommand>();
    bptest::Describe<WeakPtr<CResearchCommand>>();
    bptest::Describe<ResearchCommandList>();
    return researchdb::Cases<researchdb::Native>(argc>1 ? std::atoi(argv[1]):256);
}
