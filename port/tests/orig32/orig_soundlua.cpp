#include "sound_events.h"
#include "script_state.h"
#include "../soundlua_script.inc"
namespace soundtest {
static U __stdcall Listen(U,int index,Point* p,Point* v,Point* f,Point* u) {
    Check(!index);
    Listener(p,v,f,u);
    return 0;
}
static U __stdcall Volume(Event* e,float v) {
    if (e) std::printf(" volume%d:%08x",e->id,Bits(v));
    return !e;
}
static void __cdecl Once(U,U) {}
static void __thiscall List(U,const char* path,const char* pattern,U recurse,console32::Args*) {
    Check(!std::strcmp(path,"/sounds/mod") && !std::strcmp(pattern,"*.fev") && recurse);
}
static void Reflect() {
    U type=bvser32::Lookup(0x15324c0);
    Check(Word(type+8)==32);
    std::printf("%s\n",reinterpret_cast<char*>(Call(bvser32::Slot(type,3),{0,type})));
    U object[2]{},copy[2]{},storage[8]{},ref[2]{};
    Check(Call(Word(type+0x48),{},{P(object)})==P(object));
    Check(!Word(object[0]) && Word(object[0]+0x18)==0);
    const char* text="a long event name that must be allocated";
    Call(0x405770,{0,object[0]+4},{P(text),U(std::strlen(text))});
    Check(Call(Word(type+0x4c),{},{P(copy),P(object)})==P(copy));
    Check(copy[1]==type && !std::strcmp(reinterpret_cast<Text*>(copy[0]+4)->c_str(),text));
    Call(Word(type+0x50),{},{copy[0]});
    Check(Call(Word(type+0x54),{},{P(ref),P(storage)})==P(ref));
    Check(ref[0]==P(storage) && ref[1]==type);
    Call(Word(type+0x5c),{},{P(storage)});
    Check(Call(Word(type+0x58),{},{P(ref),P(storage),P(object)})==P(ref));
    U duplicate[2]{};
    Check(Call(0x5174b0,{object[0],0,0,0,P(duplicate)})==P(duplicate));
    Check(duplicate[0]==object[0] && duplicate[1]==object[1]);
    Call(Word(type+0x50),{},{object[0]});
    std::printf("%s\n",reinterpret_cast<Text*>(storage+1)->c_str());
    Call(Word(type+0x5c),{},{P(storage)});
}
static void Show(U group) {
    for (U entry=Word(group+4);entry;entry=Word(entry+16))
        std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(entry+4)),
                    reinterpret_cast<const char*>(Word(entry+8)),reinterpret_cast<const char*>(Word(entry+12)));
}
static void Run(int count) {
    EventSystem system;
    InitEvents(system);
    system.slots[34]=Method(Listen);
    HookJump(0xdf4a00,reinterpret_cast<void*>(Volume));
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    U methods[]{0,0,0,0,0,0,Method(List)},table=P(methods),disk[23]{};
    disk[22]=P(&table);
    Word(0x18ca488)=P(disk);
    for (U init:{0x1066540,0x1066560,0x1066b20,0x1066b30,0x1066b50}) Call(init);
    for (U addr=0x1066b70;addr<0x1066c50;addr+=16) Call(addr);
    Call(0x1066e10);
    Call(0x108dbe0);
    for (U addr=0x108dc00;addr<0x108dcf0;addr+=16) Call(addr);
    Reflect();
    Show(0x1528284);
    Show(0x1528294);
    Word(manager+0x134)=1;
    for (int i=0;i<count;++i) {
        attempt=unsigned(i);
        std::printf("%d",i);
        Word(manager)=i%11 ? P(&system) : 0;
        *reinterpret_cast<bool*>(0x18ca4cd)=i%17==2;
        *reinterpret_cast<bool*>(0x18ca4ce)=!!(i&1);
        *reinterpret_cast<bool*>(0x1527723)=!!(i&2);
        *reinterpret_cast<bool*>(manager+0x110)=false;
        randomValue=unsigned(i)%100;
        for (auto& e:system.events) e.state=unsigned(1+(e.id+i)%3);
        Point p{float(i),0,1},v{1,2,-3},f{0,0,1},u{0,1,0};
        Call(0x5110f0,{manager,0,P(&u)},{P(&p),P(&v),P(&f)});
        Call(0x512040,{},{0,P(&p),0,P(&f)});
        script32::State vm;
        Call(0x500e80,{0x1528284,0,0,0,0,P(vm.wrapper)});
        Check(!vm.Run("assert(type(Sound)=='function' and PlaySound==nil)"));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        Check(vm.Top()==1);
        Call(0x426690,{},{vm.Get(),1});
        U& top=Word(vm.Get()+0x20);
        const U base=top;
        Word(base)=1;
        Word(base+4)=1;
        top+=8;
        Check(Call(0x513400,{P(vm.wrapper)})==1 && top==base+8);
        Check(Call(0x513c20,{},{P(vm.wrapper)})==1 && Word(base+8)==3);
        Check(Word(base+12)==Bits(float(int(Word(manager+0x118)))));
        Call(0x426690,{},{vm.Get(),2});
        for (U fn:{0xa9ee50,0xa9eed0,0xa9f4b0,0xa9f520,0xa9f920}) Check(!Call(fn));
        Check(!Call(0xa9ef60) && *reinterpret_cast<bool*>(0x18f0c90));
        Check(!Call(0xa9f000) && !*reinterpret_cast<bool*>(0x18f0c90));
        Word(base)=3;
        Word(base+4)=Bits(float(i%10)-1.25f);
        top+=8;
        Check(!Call(0xa9f020,{},{vm.Get()}));
        Check(Call(0xa9f0f0,{},{vm.Get()})==1 && Word(base+8)==3);
        Check(Call(0xa9f190,{},{P(vm.wrapper)})==1 && Word(base+16)==3);
        Check(Word(base+12)==Bits(float(int(Word(manager+0x118)))) && Word(base+12)==Word(base+20));
        Check(Call(0xa9f8a0)==1 && top==base+24);
        Check(Call(0xa9f9c0,{P(vm.wrapper)})==1 && Word(base+24)==1 && !Word(base+28));
        std::printf(" level=%d",int(Word(manager+0x118)));
        Call(0x426690,{},{vm.Get(),4});
        if (vm.Run(Chunk(attempt).c_str())) {
            std::fprintf(stderr,"%s\n",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
            std::abort();
        }
        Check(!vm.Top());
        Check(*reinterpret_cast<bool*>(0x18f0c90));
        Check(!vm.Run("UnlockSoundProcess()","@unlock") && !*reinterpret_cast<bool*>(0x18f0c90));
        std::printf(" [%s:%d:%d]\n",reinterpret_cast<Text*>(manager+0x5c)->c_str(),
                    int(Word(manager+0x118)),*reinterpret_cast<bool*>(manager+0x110));
    }
    Call(0x10be600);
    Call(0x109c130);
    Finish();
}
} // namespace soundtest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    soundtest::Run(argc>1 ? std::atoi(argv[1]) : 256);
}
