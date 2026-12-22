#include "camera_script.h"

namespace camref {
using namespace bvser32;
struct Original : camerascript32::Camera {
    using Camera::Camera;
    scripttask32::Stage stage;
    void Inspect(const char* name) {
        U ref[2]{},base[2]{};
        Check(Call(Slot(object,1),{0,object},{P(ref)})==P(ref));
        Check(ref[0]==c && ref[1]==0x18ecdd0);
        Call(0xb5ca20,{},{P(base),P(ref),Lookup(0x15310f0)});
        Check(base[0]==object);
        Call(0xb5ca20,{},{P(base),P(ref),Lookup(0x15315cc)});
        Check(base[0]==event);
        for (auto slot:{object+12,object+32}) {
            Check(Call(0x4ff940,{0,0,0,0,0,slot})==event);
            Check(Call(0x9c88f0,{0,0,0,0,0,slot},{P(state.wrapper)})==c);
        }
        auto code=std::string("assert(GetCamera('")+name+"')==current and GetCamera('worldcamera')==nil)";
        Check(!state.Run(code.c_str()));
        std::printf("%s %s ",reinterpret_cast<const char*>(Call(0x9c1600)),
                    reinterpret_cast<const char*>(Call(0x9b9bb0,{0,c})));
    }
    void Wait(int count,bool set) {
        Call(0x406b10,{},{event,U(set)});
        for (int i=0;i<count;++i) {
            U task=Call(0xefe00e,{},{0x38});
            Call(0x4fe650,{},{task,object+(i%2?32u:12u)});
            Check(stage.NewThread(task));
        }
        stage.Tick();
    }
    void Record() {
        int waiting=0;
        U head=stage.Head(true);
        for (U p=Word(head+4);p!=head;p=Word(p+4)) ++waiting;
        std::printf("%u %d ",Word(event+4)&255,waiting);
    }
    void Signal() { Call(0x406b10,{},{event,1});stage.Tick(); }
    void Finish() {
        Remove();
        Check(!state.Run("assert(not GetCamera('WorldCamera') and not GetCamera('LongSecondaryCameraName'))"));
        Check(!state.Top());
        for (bool waiting:{false,true}) Check(Word(stage.Head(waiting)+4)==stage.Head(waiting));
    }
};
} // namespace camref
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    camerascript32::Setup();
    auto rc=camref::Run<camref::Original>(argc,argv);
    camerascript32::Finish();
    return rc;
}
