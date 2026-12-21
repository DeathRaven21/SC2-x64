#include "transportbase_fixture.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/EntityRecords.h"
#include "../src/moho/Unit.h"
#include <optional>

namespace transportbase {
using namespace Moho;
struct Probe : Listener<EAiTransportEvent> {
    void OnEvent(EAiTransportEvent) override { Check(false); }
};
struct Native {
    CAniDefaultSkel skeleton;
    std::shared_ptr<CAniPose> pose=std::make_shared<CAniPose>();
    void Bind(U i) {
        WeakLink* first=nullptr;
        ScopedWeakPtr<Entity> before,after;
        if (i&1) before.WeakLink::Set(&first);
        {
            SEntAttachInfo entry;
            Check(!entry.mParent.Get());
            Print(entry.mParentBone);Print(entry.mBone);Print(entry.mOffset);
            if (i&2) entry.mParent.WeakLink::Set(&first);
            {
                CAiTransportImpl::Attachment lock;
                if (i&4) lock.unit.WeakLink::Set(&first);
                if (i&8) after.WeakLink::Set(&first);
            }
            for (auto* p=first;p;p=p->mNext)
                Print(U(p==&before ? 1:p==&entry.mParent ? 2:3));
        }
        Check(first==((i&8) ? &after:(i&1) ? &before:nullptr));
        for (auto* p=first;p;p=p->mNext) Print(U(p==&before ? 1:3));
        pose->mSkeleton=(i&16) ? &skeleton:nullptr;
        for (int index:{-1,0,1,16}) {
            auto* bone=pose->SourceBone(index);
            Check(!bone || bone==skeleton.Bones().data());
            Print(U(bone!=nullptr));
        }
    }
    void Events(U i) {
        Probe probes[capacity];
        U n=(i/2)%(capacity+1);
        auto channel=std::make_unique<CAiTransportImpl>();
        for (U j=0;j<n;++j) channel->Subscribe(probes[j]);
        channel.reset();
        for (U j=0;j<n;++j) {
            Print(U(probes[j].Subscribed()));
            probes[j].Unsubscribe();
        }
        gpg::DListNode ring,nodes[capacity];
        for (U j=0;j<n;++j) nodes[j].MoveToTailOf(&ring);
        ring.Unlink();
        for (U j=0;j<n;++j) {
            Print(U(!nodes[j].Empty()));
            nodes[j].Unlink();
        }
    }
    void Storage(U i) {
        gpg::DListNode sets;
        {
            STransportPickUpInfo pickup;
            pickup.mPending.MoveToTailOf(&sets);
            pickup.mPending.mMembers.resize(i%12,nullptr);
        }
        Check(sets.Empty());
        std::string name(i&1 ? 31:7,'x');
        CAiTransportImpl::Bones bones(i%5);
        {
            auto item=std::make_pair(name,bones);
            Check(item.first.size()==name.size());
        }
        std::map<std::string,CAiTransportImpl::Bones> table;
        if (i&2) table.emplace(name,bones);
        Print(U(table.size()));Print(U(bones.size()));
    }
};
} // namespace transportbase
int main(int argc,char** argv) { return transportbase::Run<transportbase::Native>(argc,argv); }