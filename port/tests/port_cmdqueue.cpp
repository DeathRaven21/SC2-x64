#include "cmdqueue_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/RWeakPtrType.h"
#include "../src/moho/Unit.h"

namespace cmdqueue {
using namespace Moho;
using namespace gpg;
using Status=EUnitCommandQueueStatus;
using Entry=Listener<Status>;
using Channel=Broadcaster<Status>;
using Queue=CUnitCommandQueue;
using Immediate=CUnitCommandIL;
struct Node final : Entry {
    U index=0;
    void OnEvent(Status s) override { Show(index);Show(U(s)); }
};

struct Native {
    Unit unit;
    CUnitCommand commands[slots];
    Node entries[listeners];
    Queue original;
    Immediate immediate;
    std::unique_ptr<Queue> next;
    std::unique_ptr<Immediate> instant;
    Queue* q=&original;
    Immediate* il=&immediate;
    explicit Native(bool valid) : original(valid?&unit:nullptr),immediate(original.mUnit) {
        for (U i=0;i<listeners;++i) entries[i].index=i;
        for (U i=0;i<slots;++i) commands[i].mConstant.mId=int(i+40);
    }
    ~Native() {
        // These are archive-only links, with no corresponding live orders.
        // Remove them before the queue's live simulation cleanup.
        original.mCommands.clear();
        q->mCommands.clear();
        for (auto& l:entries) l.Unsubscribe();
    }
    static void Init() {
        COMMAND_RegisterQueues();
        SER_RunHelpers();
        bptest::Describe<Status>();
        bptest::Describe<Channel>();
        RTYPE_Register(&typeid(Node),bptest::Describe<Entry>());
        bptest::Describe<Queue>();
        bptest::Describe<Immediate>();
    }
    static void Finish() {}
    void Push(bool now,U i) {
        auto* cmd=i<slots ? commands+i:nullptr;
        if (now) il->Append(cmd);
        else InsertWeak(q->mCommands,q->mCommands.size(),1,ScopedWeakPtr<CUnitCommand>(cmd));
    }
    U Id(const CUnitCommand* cmd) const { return cmd ? U(cmd-commands):slots; }
    void Subscribe(U index) { q->Subscribe(entries[index]); }
    void Notify(U event) { q->Notify(Status(event)); }
    void Values(U type,U last,U value) {
        q->mType=EUnitCommandType(type);q->mLastType=EUnitCommandType(last);
        q->mUnknown24=value;
        q->ResetDirty();
        q->mUnknown29=true;
    }
    void Trace() {
        Show(q->mUnit==&unit);Show(il->mUnit==&unit);
        Show(q->mType); Show(q->mLastType); Show(q->mUnknown24);
        Show(q->Dirty()); Show(q->mUnknown29);
        Show(Id(q->Front())); Show(Id(q->Second())); Show(Id(q->Back()));
        for (U i=0;i<q->mCommands.size()+2;++i) Show(Id(q->At(i)));
        for (U i=0;i<=slots;++i) Show(q->FindId(int(i+40)));
        std::putchar('/');
        for (auto& link:il->mCommands) Show(Id(link.Get()));
        std::putchar('/');
        for (auto* it=q->First();it;it=q->Next(*it)) Show(static_cast<Node*>(it)->index);
    }
    void Save(FILE* f,U mode) {
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        w.PreRegisterOwned(REF_MakeDynamic(&unit));
        for (auto& cmd:commands) w.PreRegisterOwned(REF_MakeDynamic(&cmd));
        for (auto& l:entries) w.PreRegisterOwned(REF_MakeDynamic(static_cast<Entry*>(&l)));
        RRef owner{};
        for (bool now:{false,true}) {
            auto ref=now?REF_Make(il):REF_Make(q);
            if (mode<2) {
                w.WritePointer(ref,kTrackOwned,&owner);
                w.WritePointer(ref,kTrackUnowned,&owner);
            } else {
                SerSaveConstructResult result;
                ref.mType->mSerSaveConstructArgs(&w,ref.mObj,0,&owner,&result);
                Check(result.mState==kTrackUnowned && result.mSaveFields);
                if (mode==2) w.Write(ref.mType,ref.mObj,&owner);
                else ref.mType->mSerSave(&w,ref.mObj,0,&owner);
                if (mode==4 && now) ref.mType->mSerSave(&w,ref.mObj,0,&owner);
            }
        }
        for (U i=0;i<=listeners;++i) {
            Entry* p=i==listeners?nullptr:entries+(i+mode)%listeners;
            Check(&RListenerRType<Status>::WriteReference(w,p,&owner)==&w);
        }
        w.Write(RTYPE_Of<Channel>(),static_cast<Channel*>(q),&owner);
    }
    void Load(FILE* f,U mode) {
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        r.PreRegister(REF_MakeDynamic(&unit));
        for (auto& cmd:commands) r.PreRegister(REF_MakeDynamic(&cmd));
        for (auto& l:entries) r.PreRegister(REF_MakeDynamic(static_cast<Entry*>(&l)));
        RRef owner{};
        for (bool now:{false,true}) {
            auto* type=now?RTYPE_Of<Immediate>():RTYPE_Of<Queue>();
            void* obj=nullptr;
            if (mode<2) {
                auto* p=r.ReadPointer(&owner);
                obj=p->mObj;
                Check(obj && p->mType==type && p->mState==kTrackUnowned);
                p->mState=kTrackOwned;
                if (now) Check(RWeakPtrType<Immediate>::ReadTarget(&r,&owner)==obj);
                else Check(RWeakPtrType<Queue>::ReadTarget(&r,&owner)==obj);
            } else {
                SerConstructResult made;
                type->mSerLoadConstruct(&r,0,&owner,&made);
                obj=made.mObj;
                Check(obj && made.mType==type && made.mState==kTrackUnowned && made.mLoadFields);
                if (!now) {
                    static_cast<Queue*>(obj)->ResetDirty();
                    static_cast<Queue*>(obj)->mUnknown29=true;
                }
                if (mode==2) r.Read(type,obj,&owner);
                else type->mSerLoad(&r,obj,0,&owner);
                if (mode==4 && now) type->mSerLoad(&r,obj,0,&owner);
            }
            if (now) instant.reset(il=static_cast<Immediate*>(obj));
            else next.reset(q=static_cast<Queue*>(obj));
        }
        for (U i=0;i<=listeners;++i) {
            Entry* p=entries;
            Check(&RListenerRType<Status>::ReadReference(r,p,&owner)==&r);
            Check(p==(i==listeners?nullptr:entries+(i+mode)%listeners));
        }
        for (auto& entry:entries) entry.Unsubscribe();
        r.Read(RTYPE_Of<Channel>(),static_cast<Channel*>(q),&owner);
    }
};
} // namespace cmdqueue

int main(int argc,char** argv) {
    return cmdqueue::Cases<cmdqueue::Native>(argc>1?std::atoi(argv[1]):256,"cmdqueue64.tmp");
}
