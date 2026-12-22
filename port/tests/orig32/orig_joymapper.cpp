#include "script_state.h"
#include "bvser.h"
#include "ref_view.h"
#include "../joymapper_fixture.h"
#include <cstdarg>

namespace joymapper {
struct Event {
    int type,button,stick,trigger;
    State* live;
    State state;
    float time;
};
static_assert(sizeof(Event)==0x40);
static U owner;
static U __cdecl User() { return owner; }
static void __cdecl Log(const char* format,...) {
    std::va_list args;
    va_start(args,format);
    std::vprintf(format,args);
    va_end(args);
}

using bvser32::Word;
struct BindingTable {
    U tree[3]{0,Call(0x9a2d40),0};
    U head=tree[1];
    BindingTable() {
        Word(head)=Word(head+4)=Word(head+8)=head;
        *reinterpret_cast<unsigned char*>(head+0x15)=1;
    }
    ~BindingTable() {
        Call(0x9a1050,{P(tree)});
        Check(!tree[1] && !tree[2]);
    }
    U Size() const { return tree[2]; }
    void Insert(U k,int v) {
        U out[2]{},pair[2]{k,U(v)};
        Check(Call(0x9a24d0,{P(tree)},{P(out),P(pair)})==P(out));
        std::printf("%u %u %d ",out[1]&255,Word(out[0]+12),int(Word(out[0]+16)));
    }
    U At(U pos) const {
        U p=Word(head);
        while (pos--) Call(0x9a2900,{0,0,P(&p)});
        return p;
    }
    void Erase(U first,U last) {
        U next=0,a=At(first),b=At(last);
        Check(Call(0x9a2590,{0,0,0,0,P(tree),P(&next)},{a,b})==P(&next));
        Check(next==b && next==At(first));
        std::printf("%u ",Size());
        U p=head;
        for (U i=0;i<Size();++i) {
            Call(0x9a2df0,{0,0,P(&p)});
            std::printf("%u %d ",Word(p+12),int(Word(p+16)));
        }
        std::puts("");
    }
};
struct Original {
    using Table=BindingTable;
    script32::State vm;
    U mapper=0;
    explicit Original(const std::string& script) {
        U base=0;
        Call(0x9a1020,{0,P(&base)});
        Check(base==0x13902dc);
        base=0;
        Check(Call(0x9a1030,{0,P(&base)},{0})==P(&base) && base==0x13902dc);
        Check(!vm.Run(script.c_str()));
        owner=P(vm.wrapper);
        Call(0x10869a0);
        Call(0x10869d0);
        Check(Call(0x9a1080,{},{P(&mapper)})==P(&mapper));
        Check(mapper==0x13902f0 && !vm.Top());
    }
    ~Original() {
        Call(0x9a10d0,{0,P(&mapper)},{0});
        Check(mapper==0x13902dc);
        Call(0x10b9800);
        Call(0x10b97e0);
        owner=0;
    }
    void Describe(int k) {
        reftest::Text id;
        Call(0x9a1550,{0,0,0,0,P(&id)},{U(k)});
        int index=int(Call(0x9a1660,{},{P(&id)}));
        int lookup=int(Call(0x9a1be0,{U(k)}));
        int reverse=int(Call(0x9a1c20,{0,0,0,0,0,U(k)}));
        int map=int(Call(0x9a1fa0,{0,P(&mapper)},{U(k)}));
        int unmap=int(Call(0x9a1ff0,{0,P(&mapper)},{U(k)}));
        std::printf("%s %d %d %d %d %d\n",reftest::Data(id),index,lookup,reverse,map,unmap);
    }
    void Remap(const Trial& t) {
        auto live=t.current;
        Event e{},out{};
        Call(0x9a3140,{P(&e),P(&live)});
        Check(!e.type && e.live==&live && !std::memcmp(&e.state,&live,sizeof live));
        Event copy{t.type,t.button,t.stick,t.trigger,&live,t.saved,t.time};
        Call(0x9a3170,{P(&e),0,P(&copy)});
        Call(0x9a3170,{P(&e),0,P(&e)});
        int code=int(Call(0x9a1810,{0,P(&e)}));
        Check(Call(0x9a1e50,{0,P(&mapper)},{P(&out),P(&e)})==P(&out));
        Check(out.live==&e.state);
        std::printf("%d %d %d %d %d ",code,out.type,out.button,out.stick,out.trigger);
        floats::Print(out.time);
        Print(e.state);Print(out.state);Print(live);std::puts("");
    }
};
} // namespace joymapper
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    HookJump(0xac1100,reinterpret_cast<void*>(&joymapper::User));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(&joymapper::Log));
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    return joymapper::Run<joymapper::Original>(argc,argv);
}
