#include "bvser.h"
#include "console.h"
#include "classic_locale.h"
#include "vector_length.h"
#include "../userfog_fixture.h"

namespace userfog {
using bvser32::Word;
struct Original {
    U session[0x55c/4]{},focus[0x2c0/4]{},focusGrid[12]{},army[16][0x2c0/4]{};
    U slots[16]{},grids[16][12]{},allies[16]{},sources[4]{};
    std::array<signed char,64*32> pixels[16]{};

    static void Start() {
        console32::SetupCommands();
        Call(0x108dd50);
        auto* command=console32::FindCommand("ren_FogIntensity");
        Check(command && command->value==0x1526544);
        std::printf("%s [%s] %d\n",command->name,command->help,int(Word(command->value)));
    }
    static void Stop() {
        Call(0x10be680);
        Check(!console32::FindCommand("ren_FogIntensity"));
        console32::FinishCommands();
        Check(Call(0xaa5790)==0x3fffffffu);
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0xaa5230);
        Check(vector32::captured);
    }
    static int Set(const char* line) {
        console32::ExecuteCommand(line);
        return int(Word(0x1526544));
    }
    explicit Original(const Trial& q) {
        session[0x408/4]=P(slots);
        session[0x40c/4]=P(slots+q.n);
        focus[0x264/4]=P(session);
        focus[0]=q.focus;
        focus[0x40/4]=P(focusGrid);
        focusGrid[2]=q.width;
        focusGrid[3]=q.height;
        for (U j=0;j<q.n;++j) {
            slots[j]=P(army[j]);
            allies[j]=q.Allies(j);
            army[j][0x100/4]=P(&allies[j]);
            army[j][0x104/4]=P(&allies[j])+4;
            army[j][0x40/4]=P(grids[j]);
            grids[j][1]=P(pixels[j].data());
            grids[j][2]=q.width;
            grids[j][3]=q.height;
            for (U i=0;i<q.width*q.height;++i) pixels[j][i]=q.Cell(j,i);
        }
    }
    ~Original() {
        Call(0xaa4090,{0,0,0,0,P(sources)});
        Check(!sources[1] && !sources[2] && !sources[3]);
    }
    void Write(const Trial& q,Image& image) {
        U begin=P(image.data()),out[]{0,0,begin,begin+U(image.size()),begin+U(image.size())};
        Call(0xaa2f50,{0,P(focus)},{P(q.rect),q.pitch,P(out)});
    }
    void Mask(const Trial& q,const int* r,Image& image) {
        session[0x4c0/4]=q.focus;
        session[0x550/4]=P(image.data());
        session[0x554/4]=session[0x558/4]=P(image.data())+U(image.size());
        Call(0xa8bf80,{0,0,0,0,0,q.pitch},{P(session),P(r),q.height/2});
    }
    U Gather(const Trial& q) { return Call(0xaa2dd0,{},{P(session),q.focus,P(sources)}); }
    U Size() const { return (sources[2]-sources[1])/4; }
    U Capacity() const { return (sources[3]-sources[1])/4; }
    void Insert(U pos,U id) {
        Call(0xaa5070,{P(&grids[id][1])},{P(sources),sources[1]+4*pos});
    }
    U At(U index) {
        U slot=Call(0xaa40c0,{P(sources),0,index});
        Check(slot==sources[1]+4*index);
        for (U j=0;j<16;++j) if (grids[j][1]==Word(slot)) return j;
        std::abort();
    }
};
} // namespace userfog
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    return userfog::Run<userfog::Original>(argc,argv);
}
