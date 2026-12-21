#include "../src/moho/Camera.h"
#include "../src/moho/DebugOverlay.h"
#include "../src/moho/Sim.h"
#include "blueprint_types.h"
#include "debugreg_fixture.h"

namespace debugreg {
using namespace Moho;
struct Sample final : RDebugOverlay {
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RDebugOverlay>(); }
};
struct Descriptor final {
    RDebugOverlayClass data{typeid(RDebugOverlay),"RDebugOverlay",".?AVRDebugOverlay@Moho@@",
                            sizeof(RDebugOverlay),nullptr,nullptr,nullptr};
};
struct Native {
    Descriptor items[3];
    static void Init() {
        RegisterDebugOverlayBase();
        auto* meta=bptest::Describe<RDebugOverlayClass>();
        auto* base=bptest::Describe<RDebugOverlay>();
        bptest::CheckObject(base,meta);
        Check(RDebugOverlayClass::Registry().Empty());
    }
    explicit Native(unsigned n) {
        Sim sim;
        draw::Camera camera;
        if (n&1) sim.mDebugCamera=&camera;
        Check(sim.DebugCamera()==((n&1) ? &camera : nullptr));
        gpg::DListNode head;
        {
            Sample item;
            item.MoveToTailOf(&head);
            item.BeatComplete(sim);
            Check(!head.Empty() && !sim.mPendingRequest);
        }
        Check(head.Empty());
        for (auto& item:items)
            bptest::CheckObject(&item.data,gpg::RTYPE_Of<RDebugOverlayClass>());
    }
    void Set(unsigned i,const char* label,const char* help) {
        items[i].data.Register(label,help);
    }
    void Show() {
        auto* head=&RDebugOverlayClass::Registry();
        unsigned count=0;
        for (auto* node=head->mNext;node!=head;node=node->mNext) {
            Check(++count<=3 && node->mPrev->mNext==node && node->mNext->mPrev==node);
            auto* t=static_cast<RDebugOverlayClass*>(node);
            std::printf("%s|%s\n",t->Label(),t->Help());
        }
        Check(count==3);
    }
    static void Finish() { Check(RDebugOverlayClass::Registry().Empty()); }
};
} // namespace debugreg
int main(int argc,char** argv) { return debugreg::Run<debugreg::Native>(argc,argv); }
