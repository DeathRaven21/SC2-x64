#include "camweak_fixture.h"
#include "../src/moho/UserCommand.h"
#include "../src/moho/CameraUpdate.h"
#include "gpg/DListNode.h"
#include <algorithm>

namespace camweak {
using namespace Moho;
using Link=ScopedWeakPtr<UserEntity>;
struct Player {
    UserEntity unit[owners];
    gpg::managed_fastvector_n<Link,local> visible;
    void Insert(U pos,const U* ids,U count) {
        Link buffer[24];
        for (U j=0;j<count;++j)
            if (ids[j]<owners) buffer[j].Set(unit+ids[j]);
        InsertVisibleRange(visible,pos,buffer,buffer+count);
    }
    void Repeat(U pos,U start,U len) {
        InsertVisibleRange(visible,pos,visible.begin()+start,visible.begin()+start+len);
    }
    void Expire(U j) { WEAK_InvalidateAll(unit[j].mWeakHead); }
    void Collections(U trial) {
        UserSelection selected;
        std::vector<Link> tracked;
        tracked.reserve(owners);
        for (U j=0;j<owners;++j) {
            auto* subject=unit+(j+trial)%owners;
            selected.try_emplace(subject,subject);
            tracked.emplace_back(subject);
        }
        const auto selectedCount=U(selected.size());
        Print(selectedCount);Print(U(tracked.size()));
        if (trial&1) selected.clear();
        Print(U(selected.size()));
        gpg::DListNode list,a,b;
        a.MoveToTailOf(&list);
        b.MoveToTailOf(&list);
        (trial&1?a:b).Unlink();
        Check(list.mPrev==list.mNext && list.mNext==(trial&1?&b:&a));
        (trial&1?b:a).Unlink();
        Check(list.Empty());
    }
    void Clear() { visible.ResetStorage(); }
    void Report(U count) {
        Check(visible.size()==count);
        Print(U(visible.capacity()));Print(U(visible.IsInline()));
        for (auto& v:visible) std::putchar('0'+(v.Get()?int(v.Get()-unit):int(owners)));
        for (auto& u:unit) {
            std::putchar('/');
            U seen=0;
            for (auto* p=u.mWeakHead;p;p=p->mNext) {
                auto* entry=static_cast<Link*>(p);
                Check(++seen<=count && entry>=visible.begin() && entry<visible.end());
                std::printf("%u,",U(entry-visible.begin()));
            }
        }
    }
};
} // namespace camweak

int main(int argc,char** argv) { return camweak::Run<camweak::Player>(argc,argv); }
