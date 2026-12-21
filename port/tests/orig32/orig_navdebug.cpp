#include "console.h"
#include "classic_locale.h"
#include "navigation_agent.h"
#include "../navdebug_fixture.h"

namespace navdebug {
using namespace nav32;
using console32::ExecuteCommand;

struct Original {
    U sim[0x934/4]{};
    U manager=0,paths=0,handle=0,second=0,agent=0,group=0,route=0,state=0;
    B values[64]{};
    Grid grid{8,8,values};
    Original() {
        Write(0x1520584,Bits(1.5f));Write(0x1520588,Bits(1));
        Byte(0x18ca66a)=0;
        Call(0xb428a0,{0,0,0,0,P(&manager)});
        Call(0xb4dae0,{0,0,0,0,P(&paths)});
        sim[0x930/4]=P(&manager);sim[0x92c/4]=P(&paths);
        Write(0x18ca52c,P(sim));
    }
    ~Original() {
        Write(0x18ca52c,0);
        Write(group+12,0);Write(agent+0x78,0);Write(agent+0x7c,0);
        Write(agent+0xac,0);Write(state+0x6c,0);Write(manager+0x60,0);
        for (U h:{handle,second}) {
            Call(0xb41c20,{0,0,0,0,0,Read(Read(h))},{manager});
            Call(0xbbc8a0,{},{h});
        }
        Call(0xb42900,{0,0,0,0,0,P(&manager)});
        Call(0xb4db50,{0,0,0,0,0,P(&paths)});
    }
    U Agent(float x,float z) {
        float dir[]{0,1};
        return Call(0xb42950,{P(&manager)},{Bits(x),Bits(z),P(dir)});
    }
    void Run(const char* input) { ExecuteCommand(input); }
    void Prepare(U i) {
        Call(0xb429d0,{P(&manager),0,0,0,P(&handle)});
        group=Read(handle);
        agent=Agent(1,2);
        Byte(Read(agent+8)+0x35)=B(i%9);
        Call(0xb37ac0,{0,0,0,0,agent},{P(&handle)});
        Call(0xb4dbb0,{8,8},{P(&paths),0});
        float goal[]{2,3};
        auto h=Call(0xb4d880,{},{paths,P(&paths),0,P(goal),0,0});
        route=Read(h);
        state=Read(Read(Read(route)));
        Byte(state+0x18)=0x20;
        Byte(group+10)=2;
    }
    void Settings() {
        Out(Byte(0x18ca66a));
        Out(Read(0x1520584));Out(Read(0x1520588));
        Out(Read(group+0x50));Out(Byte(group+10));
        Out(Call(0xb4de00,{P(&paths)})&255);Out(Call(0xb4ddf0,{P(&paths)})&255);
        Out(Byte(state+0x18));
        Byte(group+10)&=~8u;
    }
    void Join(U i) {
        Call(0xb429d0,{P(&manager),0,0,0,P(&second)});
        Out(Read(Read(second)+0x50));
        for (U j=0;j<i%8+1;++j) {
            auto a=Agent(float(j),0);
            U radius=Bits(float((i*31+j*13)%48+1)*.125f);
            Write(Read(a+8),radius);
            Out(Call(0xb380d0,{0,0,0,0,0,0,radius})&255);
            Call(0xb37ac0,{0,0,0,0,a},{P(&handle)});
        }
    }
    void Layout() {
        Call(0xb382a0,{},{group});
        Out(Byte(group+10));Out(Byte(group+0x54));Out(Read(group+0x58));
        auto slots=Read(group+0x84);
        for (U i=Read(slots+0x38);i;i=Read(slots+64*i+0x38)) {
            U slot=slots+64*i;Out(Byte(slot+8));Out(Byte(slot+9));
            Out(Read(slot+12));Out(Read(slot+16));
        }
    }
    void Select(U mode,U i) {
        Write(manager+0x60,agent);
        Write(agent+0xac,mode?P(grid.owner):0);
        Write(agent+0x78,mode==2 || mode==3 ? route:0);
        Write(agent+0x7c,mode==4 ? route:0);
        Write(state+0x6c,mode>=3 ? P(grid.owner):0);
        if (mode>=3) Write(group+12,route);
        if (mode==4) {
            U out[2]{},entry[]{Read(agent),0x30002,0xffff};
            Call(0xb4ec50,{state+0x44},{P(out),P(entry),P(entry+1)});
            entry[0]=10+i;entry[1]=0x50004;
            Call(0xb4ec50,{state+0x44},{P(out),P(entry),P(entry+1)});
        }
    }
    void Inspect() {
        Out(Read(state+0x44));
        Out(Read(agent+0x78)!=0);Out(Read(agent+0x7c)!=0);
        Out(Call(0xb4de30,{P(&paths)}));
    }
};

int Main(int argc,char** argv) {
    ClassicLocale32 locale;
    console32::SetupCommands();
    nav32::Redirect();
    HookJump(0xbbb800,reinterpret_cast<void*>(std::realloc));
    console32::Handler handler(1,Output);
    handler.Add();
    for (U i=0;i<8;++i) {
        Call(0x106e100+i*64);
        auto* entry=console32::FindCommand(commands[i]);
        if (!entry) return 1;
        std::printf("%s %s\n",entry->name,entry->help);
    }
    int result=Run<Original>(argc,argv);
    for (auto name:commands) console32::Destroy(*console32::FindCommand(name));
    console32::FinishCommands();
    return result;
}
} // namespace navdebug
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return navdebug::Main(argc,argv);
}