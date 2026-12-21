#include "blueprint_types.h"
#include "unitcmd_fixture.h"
#include "../src/moho/CUnitCommand.h"
#include "../src/moho/RWeakPtrType.h"

namespace unitcmd {
using namespace Moho;
using namespace gpg;
using Weak=WeakPtr<CUnitCommand>;
using Entry=Listener<ECommandEvent>;
using Channel=Broadcaster<ECommandEvent>;
static RType *command,*eventType,*weak,*channel;
struct Native;
struct Node final : Entry {
    Native* state=nullptr;
    void OnEvent(ECommandEvent) override;
};

struct Native {
    std::unique_ptr<CUnitCommand> slots[4];
    Node listeners[6];
    U action=0;
    auto& Main() { return *slots[0]; }
    Native() {
        for (auto& l:listeners) l.state=this;
        for (U i=0;i<4;++i) {
            slots[i]=std::make_unique<CUnitCommand>();
            bptest::CheckObject(slots[i].get(),command);
            Check(CUnitCommand::InstanceCount()==int(i+1));
            auto ref=REF_UpcastStatic(slots[i]->GetDerivedObjectRef(),channel);
            Check(ref.mObj==static_cast<Channel*>(slots[i].get()));
        }
    }
    static void Init() {
        CUnitCommand::RegisterReflection();
        SER_RunHelpers();
        eventType=bptest::Describe<ECommandEvent>();
        channel=bptest::Describe<Channel>();
        RTYPE_Register(&typeid(Node),bptest::Describe<Entry>());
        command=bptest::Describe<CUnitCommand>();
        weak=bptest::Describe<Weak>();
        Check(weak->IsIndexed()==weak->IsPointer());
        DListNode head,a,b;
        a.MoveToTailOf(&head);b.MoveToTailOf(&head);
        a.Unlink();
        Check(head.mNext==&b && b.mPrev==&head && a.Empty() && a.mPrev==&a);
        b.Unlink();
        Check(head.Empty() && head.mPrev==&head && b.Empty() && b.mPrev==&b);
        CUnitCommand c;
        ScopedWeakPtr<CUnitCommand> link(&c);
        try { c.InsertLinked(0,0x20000000,link); std::abort(); }
        catch (const std::length_error&) {}
        try { c.InsertLinked(1,1,link); std::abort(); }
        catch (const std::out_of_range&) {}
        Check(c.mWeakHead==&link);
    }
    static void Finish() {
        Check(!CUnitCommand::InstanceCount() && !CScriptObject::InstanceCount());
    }
    void Destroy(U i) { slots[i].reset(); }
    void Defaults() {
        auto& s=Main();
        auto& c=s.mConstant;
        auto& v=s.mVariable;
        Check(!s.mWeakHead && !s.mSim && !c.mBlueprint && c.mData.empty());
        Check(s.mUnits.Link().Empty() && !s.First());
        Check(v.mEntities.empty() && v.mCells.empty() && s.mUnits.mMembers.empty());
        Show(U(v.mEntities.capacity())); Show(U(v.mCells.capacity())); Show(U(s.mUnits.mMembers.capacity()));
        Show(c.mId); Show(c.mFormationId); Raw(&c.mOrientation,16); Raw(&c.mScale,4);
        Show(v.mType); Raw(&v.mTarget,20); Raw(&v.mSecondaryTarget,20);
        Show(v.mUnknown60); Show(v.mUnknown64); Raw(&v.mUnknown68,4); Raw(&v.mUnknown6C,4);
        Show(v.mUnknown70);
        Show(s.mUnknown120); Show(s.mUnknown121);
        Show(s.mTarget.mType); Show(!!s.mTarget.mEntity.mOwner); Show(!!s.mTarget.mEntity.mNext);
        Raw(&s.mTarget.mPosition,12); Show(s.mTarget.mBone);
        Show(s.mTarget.mMobile); Show(s.mSequence);
        Show(s.mUnknown148); Show(s.mDirty); Show(s.mUnknown14A); Show(s.Flag14B()); Show(s.Flag14C());
        Check(s.mLinked.empty() && !s.mUnit.mOwner && !s.mData.State());
    }
    void Flags(U a,U b,U type,U target) {
        auto& s=Main();
        for (U i=0;i<4;++i) {
            slots[i]->mUnknown14B=(a>>i)&1;
            slots[i]->mUnknown14C=(b>>i)&1;
            Show(slots[i]->Flag14B());
            Show(slots[i]->Flag14C());
        }
        s.mVariable.mType=EUnitCommandType(type);
        s.mTarget.mType=target;
        for (U j:{0,1}) Show(s.PatrolOrAttack(j));
        for (U j:{0,1}) {
            s.mDirty=false;
            if (j) s.SetValue6C(floats::FromBits(b));
            else s.SetValue68(floats::FromBits(a));
            Raw(&s.mVariable.mUnknown68,4); Raw(&s.mVariable.mUnknown6C,4);
            Show(s.mDirty);
        }
    }
    void Insert(U kind,U id,U n,U index) {
        auto& s=Main();
        auto& v=s.mLinked;
        ScopedWeakPtr<CUnitCommand> link(id?slots[id].get():nullptr);
        U pos=index%(v.size()+1);
        auto& source=kind==3 && v.size()?v[index%v.size()]:link;
        if (kind==0) s.AppendLinked(source);
        else {
            auto it=s.InsertLinked(pos,kind==1?1:n,source);
            Check(it==v.begin()+pos);
        }
    }
    void Trace() {
        auto& s=Main();
        auto& v=s.mLinked;
        Show(U(v.size())); Show(U(v.capacity()));
        Show(s.LinkedFlagsSet());
        {
            auto copy=s.LinkedCommands();
            Check(copy.size()==v.size());
            for (U i=0;i<v.size();++i) {
                auto target=v[i].Get();
                Check(copy[i].Get()==target);
                auto* p=static_cast<Weak*>(&v[i]);
                auto ref=weak->IsIndexed()->SubscriptIndex(p,-3);
                Check(ref.mObj==target && ref.mType==command);
                Check(weak->IsIndexed()->GetCount(p)==bool(target));
                if (i<2) Lexical(weak->GetLexical({p,weak}),target);
                Show(!target?0:target==slots[1].get()?1:target==slots[2].get()?2:3);
            }
        }
        for (U i=1;i<=3;++i) {
            std::putchar('/');
            for (auto* p=slots[i]?slots[i]->mWeakHead:nullptr;p;p=p->mNext) {
                U j=0;
                while (j<v.size() && p!=&v[j]) ++j;
                Check(j<v.size());
                Show(j);
            }
        }
    }
    void Attach(U i) { Main().Subscribe(listeners[i]); }
    void Notify(U a) {
        action=a;
        std::putchar('[');
        Main().NotifyListeners();
        std::putchar(']');
        for (auto* p=Main().First();p;p=Main().Next(*p)) {
            Check(p->Subscribed());
            Show(U(static_cast<Node*>(p)-listeners));
        }
    }
    void Save(FILE* f,U event) {
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& slot:slots) w.PreRegisterOwned(REF_MakeDynamic(slot.get()));
        for (auto& l:listeners) w.PreRegisterOwned(REF_MakeDynamic(static_cast<Entry*>(&l)));
        ECommandEvent e=ECommandEvent(event);
        w.Write(eventType,&e,nullptr);
        w.Write(channel,static_cast<Channel*>(&Main()),nullptr);
        for (auto* p:{listeners+0,listeners+5,static_cast<Node*>(nullptr)})
            Check(&RListenerRType<ECommandEvent>::WriteReference(w,p,nullptr)==&w);
        for (auto& link:Main().mLinked) w.Write(weak,static_cast<Weak*>(&link),nullptr);
        w.Close();
    }
    void Load(FILE* f) {
        for (auto& l:listeners) slots[1]->Subscribe(l);
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& slot:slots) r.PreRegister(REF_MakeDynamic(slot.get()));
        for (auto& l:listeners) r.PreRegister(REF_MakeDynamic(static_cast<Entry*>(&l)));
        ECommandEvent e{};
        r.Read(eventType,&e,nullptr);
        Show(e);
        r.Read(channel,static_cast<Channel*>(&Main()),nullptr);
        for (auto* p:{listeners+0,listeners+5,static_cast<Node*>(nullptr)}) {
            Entry* value=listeners+2;
            Check(&RListenerRType<ECommandEvent>::ReadReference(r,value,nullptr)==&r);
            Check(value==p);
        }
        for (auto& link:Main().mLinked) {
            link.Set(slots[1].get());
            r.Read(weak,static_cast<Weak*>(&link),nullptr);
        }
        while (auto* p=slots[1]->First()) p->Unsubscribe();
    }
};
void Node::OnEvent(ECommandEvent e) {
    Check(e==0);
    U i=U(this-state->listeners);
    Show(i);
    switch ((state->action>>(i*2))&3) {
    case 1: Unsubscribe(); break;
    case 2: state->listeners[(i+1)%6].Unsubscribe(); break;
    case 3: state->Attach((i+2)%6); break;
    }
}
} // namespace unitcmd
int main(int argc,char** argv) {
    return unitcmd::Cases<unitcmd::Native>(argc>1?std::atoi(argv[1]):256,"unitcmd64.tmp");
}
