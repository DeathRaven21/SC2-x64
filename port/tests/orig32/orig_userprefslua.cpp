#include "blueprint.h"
#include "../userprefslua_fixture.h"

namespace prefslua {
using bvser32::Word;
struct Original {
    script32::State vm;
    U prefs[29]{},device[11]{},caps[21]{},modes[8][9]{};
    struct Renderer {
        U* methods;
        U* device;
        static U* __thiscall Get(Renderer* self) { return self->device; }
    } render;
    U methods[3]{0,0,P(reinterpret_cast<void*>(Renderer::Get))};
    Original() {
        bvser32::Redirect();
        Check(Call(0xac7f90,{},{P(prefs)})==P(prefs));
        Word(0x18f1c90)=P(prefs);
        render={methods,device};
        Word(0x18f3238)=P(&render);
        device[10]=P(caps);
        for (U f:{0x1066560,0xacad30,0xacaef0,0xacb0d0,0xacb340,0xacb530,0xacb5d0,0xacb680})
            Call(f);
        for (U p=Word(0x1528298);p;p=Word(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),
                        reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        Check(Call(0xaca9b0)==P(prefs) && Call(0xac9ad0,{0,P(prefs)})==P(prefs)+60);
        Check(!Pending() && !Call(0xacb590) && Pending());
        Clear();
        for (U f:{0xacb630,0xacb6e0}) {
            Check(Call(f,{P(vm.wrapper)})==1 && vm.Top()==1);
            U top=Word(vm.Get()+0x20);
            Check(Word(top-8)==(f==0xacb630?1u:3u));
            Check(Word(top-4)==(f==0xacb630?1u:0x3f800000u));
            Call(0x426690,{},{vm.Get(),1});
        }
    }
    ~Original() {
        Word(0x18f3238)=Word(0x18f1c90)=0;
        Call(0xac8020,{0,P(prefs)});
    }
    std::string Eval(Trial t) {
        for (U i=0;i<t.Count();++i) {
            modes[i][0]=t.Type(i);
            modes[i][1]=t.Quality(i);
        }
        caps[19]=P(modes);
        caps[20]=P(modes+t.Count());
        blueprint32::Run(vm,t.Source());
        Check(!Call(0x41f670,{},{prefs[22]}));
        return blueprint32::Result(vm);
    }
    bool Pending() const { return prefs[28]&255; }
    void Clear() { prefs[28]=0; }
};
} // namespace prefslua
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return prefslua::Run<prefslua::Original>(argc,argv);
}
