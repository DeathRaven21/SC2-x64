#include "framecapture_fixture.h"
#include "../src/moho/FrameDump.h"

namespace framecapture {
struct Sheet {
    U id=0;
    U GetTexture() const { return id+10; }
};
struct Native {
    Moho::draw::FrameDump state;
    std::shared_ptr<Sheet> sheets[4],scratch;
    bool available=false;
    U next=0,head=13;
    Native() {
        for (U i=1;i<4;++i) {
            sheets[i]=std::make_shared<Sheet>();
            sheets[i]->id=i;
        }
    }
    Native* GetRenderer() { Print(U(available)); return available?this:nullptr; }
    U* HeadColor(U i) { Check(!i); return &head; }
    void Stretch(U& src,U& dst,void* a,void* b,bool linear) {
        Check(&src==&head && !a && !b && linear);
        Print(dst);
    }
    Native* GetResources() { return this; }
    std::shared_ptr<Sheet> Readback(U& target,std::shared_ptr<Sheet> previous) {
        Print(target);
        Print(previous?previous->id:0u);
        if (previous) Check(previous.use_count()==3);
        return sheets[next];
    }
    void Begin(const Trial& s) {
        state.outputFrameNumber=s.start;
        state.remaining=s.remaining;
        state.stamp=s.stamp;
        state.directory=s.folder;
    }
    void Capture(bool ready,U target,U pick) {
        available=ready; next=pick;
        state.Submit(*this,target,scratch,[](Native&,U id,const std::string& filename) {
            Filename(id,filename.c_str());
        });
        Print(state.outputFrameNumber); Print(state.remaining); Print(U(state.Active()));
        for (U i=1;i<4;++i) Print(U(sheets[i].use_count()));
    }
    void Finish() {
        scratch.reset();
        for (U i=1;i<4;++i) Check(sheets[i].use_count()==1);
    }
};
} // namespace framecapture
int main(int argc,char** argv) {
    return framecapture::Run<framecapture::Native>(argc,argv);
}
