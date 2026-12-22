#include "custom_ai_controls.h"
#include "../customaiheading_fixture.h"

namespace customaiheading {
using namespace customaicontrols;
struct Original : Scene {
    Original() { Check(!vm.Run(setup)); }
    void Test(Case t) {
        Field(self+0x44)=t.Width();
        U heading=Create(0xc38360,t.Title(),t.Left(),t.Top(),t.Parent()?P(parent):0);
        U label=Field(heading+8);
        Check(scene[3]-scene[2]==4 && Field(scene[2])==label);
        Check(parent[11]-parent[10]==4*t.Parent() && (!t.Parent() || Field(parent[10])==label));
        Trace(Field(heading),Field(heading+4),Read(label+0x58),Read(label+0x7c),Read(label+0xa8),
              Field(label+8),Field(label+16),Field(label+12),Field(label+20),Field(label+0x4c),
              Byte(label+0x79),Field(label+0xe8),Field(label+0x40)==P(parent));
        Call(0xc38320,{},{self,heading});
        Check(scene[2]==scene[3] && parent[10]==parent[11] && !vm.Top());
    }
};
} // namespace customaiheading

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return customaiheading::Run<customaiheading::Original>(argc,argv);
}