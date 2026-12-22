#include "bdf.h"
#include "rules_digest.h"
#include "entity_catch.h"
#include "navwave_driver.h"
#include "statvalues.h"
#include "../siminit_fixture.h"
#include <cstdarg>

namespace siminit {
using bvser32::Word;
static U instance=0,attached=0;
static std::string trace;
static U __cdecl Arg(const char* option,U) {
    if (!std::strcmp(option,"/synclog")) return 0;
    Require(!std::strcmp(option,"/navdesync"));
    Word(instance+0x24)=Trace()?P(&trace):0;
    return NavigationTrace();
}
static int __cdecl PrintLog(std::string* out,const char* fmt,va_list args) {
    Require(out==&trace);
    char text[1024];
    int n=std::vsnprintf(text,sizeof text,fmt,args);
    Require(n>=0 && n<int(sizeof text));
    out->append(text,n);
    return n;
}
static void* __stdcall Scope(void* p,const stats32::Text*) { return p; }
static void __stdcall End(void*) {} // 0x406340 returns with ret 4
static int __cdecl Format(char* dst,std::size_t n,const char* fmt,va_list args) {
    return _vsnprintf(dst,n,fmt,args);
}
[[noreturn]] static int __stdcall NoFile(const char*,void*) { std::abort(); }
[[noreturn]] static int __cdecl NoOpen(const char*,const char*) { std::abort(); }
static void __cdecl Once(void*,void*) {}
static stats32::Text* __thiscall Resolve(void*,stats32::Text* out,const char* name,U flag) {
    Require(!flag);
    stats32::Init(*out,mapcosts::Virtual(name).c_str());
    return out;
}
static U State(U wrapper) { return Word(wrapper+0x1c); }
static void Run(U wrapper,const char* code) {
    Require(wrapper==Word(instance+0x8dc));
    Require(!script32::Run(State(wrapper),code,"@fixture"));
}
struct Group {
    U* vt;
    U code,unused[3]{};
    static void __thiscall Apply(Group* group,U wrapper) {
        Require(Word(Word(State(wrapper))+0x22c)==instance);
        order+=char(group->code);
        Run(wrapper,group->code=='C'?"dofile=nil loadfile=nil stages='C'":"stages=stages..'S'");
    }
    explicit Group(char stamp) : code(stamp) {
        static U slot=P(reinterpret_cast<void*>(Apply));
        vt=&slot;
    }
};
static void __thiscall Attach(U,U wrapper) {
    Require(!attached && Word(wrapper+0x14)==instance+0x96c && order=="CS");
    attached=wrapper;
}
static bool released;
static void __thiscall ReleaseSlot(U,U destroy) {
    Require(destroy==1 && !released && attached);
    for (U offset:{0x928,0x92c,0x930,0x9cc,0x9d0,0x9d4}) Require(!Word(instance+offset));
    Require(Word(instance+0x8dc)==attached);
    released=true;
}
static void __thiscall Detach(U,U wrapper) {
    Require(attached==wrapper && released);
    attached=0;
}
static U __cdecl Load(const char* path,U environment) {
    Require(attached && !environment);
    Run(attached,Script(path));
    return 1;
}
static void __thiscall TerrainTypes(U wrapper,U map) {
    Require(attached==wrapper && map==Word(instance+0x8d0));
    Run(wrapper,Terrain().c_str());
}
static void Handler(U i,U state,U handler) {
    Require(Word(0x14f4d80+12)==2);
    U block=Word(0x14f4d80+16)+20*i,entry=Word(block+16);
    Require(Word(block)==state && Word(block+4)==state && Word(block+8)==state+1);
    Require(Word(block+12)==1 && Word(entry)==8 && Word(entry+4)==0x153b18c && Word(entry+12)==handler);
    U frame[70]{};
    frame[69]=state;
    Require(entitycatch32::InvokeCatch(handler,P(frame+70))==handler+13 && frame[69]==0x31);
}
static void Test() {
    auto data=Case();
    trace.clear();
    Group core('C'),sim('S');
    Word(0x1528288)=P(&core);Word(0x152933c)=P(&sim);
    *reinterpret_cast<unsigned char*>(0x18ca66b)=0;
    ruledigest::Driver rules;
    if (trial%3) rules.Add(Mesh());
    U slots[53]{};
    slots[3]=P(reinterpret_cast<void*>(Attach));slots[5]=P(reinterpret_cast<void*>(Detach));
    slots[52]=Word(rules.raw[0]+0xd0);
    Require(slots[52]==0x5b7070);
    rules.raw[0]=P(slots);

    U vm[4]{},vt=P(vm),disk[24]{};
    mapbdf::Reader input;
    vm[3]=P(reinterpret_cast<void*>(Resolve));
    disk[0x58/4]=P(&vt);
    Word(0x18ca488)=P(disk);
    Word(0x1527ca0)=Word(P(&input));

    U bytes[0xb70/4]{},launch[0xb4/4]{},sources[6][9]{};
    auto p=instance=(trial&1) ? Call(0xefe00e,{},{sizeof(bytes)}):P(bytes);
    Require(p!=0);
    std::memset(reinterpret_cast<void*>(p),0,sizeof(bytes));
    U map=Call(0xefe00e,{},{0x1578});
    Require(map && Call(0x626fb0,{0,0,0,0,data.h},{map,data.w})==map);
    stats32::Init(*reinterpret_cast<stats32::Text*>(map+0x154c),mapcosts::source);
    launch[1]=rules.p;launch[2]=map;
    launch[0x58/4]=P(sources);launch[0x5c/4]=launch[0x60/4]=P(sources+Players());
    for (U j=0;j<Players();++j) {
        sources[j][0]=Id(j);sources[j][8]=Pauses(j);
        stats32::Init(*reinterpret_cast<stats32::Text*>(sources[j]+1),Name(j).c_str());
    }
    launch[0x68/4]=unsigned(Focus());
    stats32::Init(*reinterpret_cast<stats32::Text*>(P(launch)+0x6c),Language());

    Require(Call(0x873a30,{},{p,P(launch)})==p);
    Require(!launch[2] && Word(p+0x8d0)==map && Word(p+0x8cc)==rules.p && attached);
    Require(Word(p+0x928) && Word(p+0x930) && (Word(0x152828c)&1) && (Word(0x1529340)&1));
    Show(*reinterpret_cast<unsigned char*>(0x18ca66b));
    Show(Word(p+0x91c)&255);Show(Word(p+0x954));
    Show(Word(p+0x900));Show(Word(p+0x9ac));Show(Word(p+0x9b4));
    Show(Word(p+0xb18));Show(Word(p+0x9e0));
    Show(Word(p+0x50)&255);Show(Word(p+0x9b0));
    U manager=Word(Word(p+0x92c));
    Show((Word(manager+16)-Word(manager+12))/4);Show((Word(manager+8)-Word(manager+4))/4);
    Show(Word(p+0xb0));
    for (unsigned j=0;j<4;++j) Show(Word(p+0x58+j*4));
    Call(0x4034a0,{0,P(launch)+0x6c});
    Require(Word(p+0x94c)-Word(p+0x948)==36*Players());
    U first=0;
    Require(Call(0x880000,{P(&first),p+0x944})==P(&first) && first==Word(p+0x948));
    for (U j=0;j<Players();++j) {
        Call(0x4034a0,{0,P(sources[j]+1)});
        U player=first+36*j;
        Require(Name(j)==reinterpret_cast<stats32::Text*>(player+4)->c_str());
        Show(Word(player));Show(Word(player+32));
    }
    stats32::Text name{},result{};
    stats32::Init(name,trial&2 ? "logs/":"logs/long-folder/");
    Call(0x873930,{P(&name),trial*31337},{P(&result)});
    std::printf("%s ",stats32::Take(result).c_str());
    Call(0x4034a0,{0,P(&name)});
    Word(p+0x24)=0;
    if (trial%3==1) {
        Call(0x87ff00,{p+0x930,0});
        Call(0x87fe60,{p+0x92c,0});
        Require(!Word(p+0x930) && !Word(p+0x92c));
    } else if (trial%3==2) {
        Call(0x87fec0,{p+0x930});Word(p+0x930)=0;
        Call(0x87fe20,{p+0x92c});Word(p+0x92c)=0;
    }
    U table=P(reinterpret_cast<void*>(ReleaseSlot)),probe=P(&table);
    released=false;
    Require(!Word(p+0x9fc));
    Call(0x8802e0,{1,0,p+0x9f8});
    Word(Word(p+0x9fc))=P(&probe);
    if (trial&1) Call(0x880b20,{P(&p)});
    else Call(0x878260,{},{p});
    Require(released && !attached);
    rules.raw[0]=0x135e86c;
    Finish(trace);
}
void Setup() {
    ruledigest::Driver::Setup();
    navwave::Setup();
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    SetImport(0x10c54ac,reinterpret_cast<void*>(NoFile));
    SetImport(0x10c54a8,reinterpret_cast<void*>(NoFile));
    HookJump(0xf0124c,reinterpret_cast<void*>(NoOpen));
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0x503090,reinterpret_cast<void*>(Load));
    HookJump(0x627840,reinterpret_cast<void*>(TerrainTypes));
    HookJump(0x41f790,reinterpret_cast<void*>(Arg));
    HookJump(0x4062e0,reinterpret_cast<void*>(Scope));
    HookJump(0x406340,reinterpret_cast<void*>(End));
    HookJump(0xf04455,reinterpret_cast<void*>(PrintLog));
    HookJump(0xf21edc,reinterpret_cast<void*>(Format));
    Handler(0,59,0x8742e8);Handler(1,61,0x874340);
}
} // namespace siminit
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    siminit::Setup();
    for (;siminit::trial<unsigned(argc>1?std::atoi(argv[1]):128);++siminit::trial) siminit::Test();
    ruledigest::Driver::Finish();
}
