#include "../src/moho/UIManager.h"
#include "uiframevec_fixture.h"
#include <algorithm>

namespace uiframevec {
using namespace Moho;
struct Native {
    using Owner=std::shared_ptr<U>;
    using Slot=std::shared_ptr<CMauiFrame>;
    U tags[8]{};
    Owner owners[6];
    Slot entries[60];
    IUIManager::FrameList v;
    explicit Native(const Trial& t) {
        for (U i=1;i<6;++i) owners[i]=Owner(tags+i,[i](U*) { std::printf("-%u",i); });
        for (U i=0;i<60;++i) {
            auto r=t.refs[i];
            // The alias pointers are only copied and compared, never dereferenced.
            auto* p=r.target ? reinterpret_cast<CMauiFrame*>(tags+r.target):nullptr;
            entries[i]=Slot(owners[r.owner],p);
        }
    }
    void Fill(U n) {
        for (U i=0;i<n;++i) v.InsertRange(v.end(),entries+i,entries+i+1);
    }
    void Insert(U at,U n) { v.InsertRange(v.begin()+at,entries+24,entries+24+n); }
    void Backward(U end,U count,bool) {
        Check(std::copy_backward(entries,entries+count,v.begin()+end)==v.begin()+end-count);
    }
    void Print() const {
        std::printf("%zu/%zu %u ",v.size(),v.capacity(),unsigned(v.empty()));
        for (auto& entry:v) {
            U tag=entry ? unsigned(reinterpret_cast<U*>(entry.get())-tags):0;
            std::printf("%u.%lu ",tag,static_cast<unsigned long>(entry.use_count()));
        }
        for (U i=1;i<6;++i) std::printf("%ld ",owners[i].use_count());
    }
    void Close(U) {
        for (auto& ref:entries) ref.reset();
        for (auto& owner:owners) owner.reset();
        v.ResetStorage();
        Check(v.empty() && v.capacity()==2 && v.IsInline());
    }
};
} // namespace uiframevec
int main(int argc,char** argv) { return uiframevec::Run<uiframevec::Native>(argc,argv); }