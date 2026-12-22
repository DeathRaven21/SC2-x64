#include "framecapture_fixture.h"
#include "../src/moho/FrameDump.h"
#include "../src/moho/SceneSnapshot.h"

namespace framecapture {
struct Sheet {
    U id=0;
    U GetTexture() const { return id+10; }
};
struct Native {
    Moho::draw::FrameDump state;
    std::shared_ptr<Sheet> sheets[4],scratch,snapScratch;
    bool available=false,snapshot=false;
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
        Check(&src==&head && !a && !b && linear!=snapshot);
        Print(dst);
    }
    Native* GetResources() { return this; }
    std::shared_ptr<Sheet> Readback(U& target,std::shared_ptr<Sheet> previous) {
        Print(target);
        Print(previous?previous->id:0u);
        if (previous) Check(previous.use_count()==3+(previous==(snapshot?scratch:snapScratch)));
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
    void Projection(const Picture& p) {
        using namespace Moho::draw;
        ScreenSnapSettings::rows=p.rows;
        ScreenSnapSettings::columns=p.columns;
        Camera camera;
        std::memcpy(&camera.inverseProjection,p.matrix,sizeof p.matrix);
        Print(SnapProjection(camera,p.row,p.column));
    }
    void Snapshot(const Picture& p,bool ready,U value,U pick) {
        using namespace Moho::draw;
        ScreenSnapSettings::sequence=p.sequence;
        available=ready; next=pick; snapshot=true;
        auto target=std::make_shared<U>(value);
        CaptureSnapshot(*this,p.row,p.column,p.single,target,snapScratch,Directory,
            [](Native&,U id,const std::string& filename) { Filename(id,filename.c_str()); });
        Check(target.use_count()==1);
        Print(ScreenSnapSettings::sequence);
        for (U i=1;i<4;++i) Print(U(sheets[i].use_count()));
        snapshot=false;
    }
    void Finish() {
        snapScratch.reset();
        scratch.reset();
        for (U i=1;i<4;++i) Check(sheets[i].use_count()==1);
    }
};
} // namespace framecapture
int main(int argc,char** argv) {
    return framecapture::Run<framecapture::Native>(argc,argv);
}
