#include "fresh_spawn.h"
#include "../proplua_fixture.h"

namespace bounded {
using armycreate::Show;
struct Original {
    U sim,db,last=0;
    explicit Original(U state):sim(state),db(Word(state+0x9cc)) {
        U methods[5]{};
        Call(0x500cb0,{0,0,0,0,attached},{0x1577da4,P(methods)});
        blueprint32::Set(State(attached),methods,"prop_methods");
        blueprint32::Release(methods);
    }
    void Add(const float* pose,U tick,float mass,const char* text) {
        Word(sim+0x920)=tick;
        last=Call(0x808920,{0,P("rock"),0,0,0,sim},{P(pose),mapcosts::Bits(1),1,0});
        Verify(last && Word(last+0x2d8)==~0u);
        Word(last+0x2cc)=mapcosts::Bits(mass);
        Run(text);
        for (U pos:{0x190,0x2d8,0x2dc,0x2e0}) Show(Word(last+pos));
    }
    U Size() const { return (Word(db+0x34)-Word(db+0x30))/20; }
    U Last() const { return Word(Word(db+0x40)+4*Word(last+0x2d8)); }
    U Destroyed() const { return Word(sim+0xae4); }
    void Row(U i) const {
        U p=Word(db+0x30)+20*i,prop=Word(p+8)-4,handle=Word(p+16);
        Verify(prop && Word(prop+0x2d8)==handle && Word(Word(db+0x40)+4*handle)==i);
        Show(Word(p));Show(Word(p+4));Show(handle);Show(Word(prop+0x190));
    }
    void Remove(U i) {
        auto* row=reinterpret_cast<U*>(Word(db+0x30)+20*i);
        Call(0x760110,{0,row[2]-4});
        Call(0x76ce40,{},{db});
    }
    void Expired() {} // Retired receiver errors are checked in the native VM.
};
static void Drain(U sim,const Request&) {
    U db=Word(sim+0x9cc);
    Call(0x76ce40,{},{db});
    Verify(!taskcounts32::Count(0x807da0) && Word(db+0x34)==Word(db+0x30));
}
static void Test(U n) {
    HookJump(0xefdd2e,reinterpret_cast<void*>(runtime32::TypeName));
    bind32::EntitiesSession catalog(records);
    catalog.Publish();
    std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
    World w{Sample(0)};
    RunGame(w,Plan{},catalog.rules,P(reinterpret_cast<void*>(FileInfo)),true,[&](U sim,const Request&) {
        Original driver(sim);
        Cases::Run(driver,n);
    },0,Drain);
}
} // namespace bounded

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace bounded;
    Prepare();
    Call(0x107d850);Call(0x107d860);
    for (U p=Word(0x152933c);p;p=Word(p+16)) {
        auto* category=reinterpret_cast<const char*>(Word(p+8));
        if (category && !std::strcmp(category,"Prop"))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(p+4)),
                        category,reinterpret_cast<char*>(Word(p+12)));
    }
    Test(argc>1?U(std::atoi(argv[1])):1152);
    FinishSpawn();
}
