#include "entity_spawn.h"
#include "vector_unwind.h"
#include "vector_length.h"
#include "../mesh_fixture.h"

namespace meshfixture {
using namespace spawn32;
static U records[4][3];
static U __cdecl Read(U out,const char* name,U watcher) {
    Check(!watcher);
    U i=Lookup(name);
    Word(out)=i;
    Word(out+4)=i?P(records[i]):0;
    if (i) ++records[i][1];
    return out;
}
static U __fastcall Find(U rules,U,U key) {
    return !std::strcmp(Text(key),"visual")?Word(rules+4):0;
}
struct Driver {
    U body[0x2c8/4]{},sim[0xb00/4]{},primary[36]{},fallback[36]{},vt[18]{},rules[2]{P(vt),P(primary)};
    U e=P(body),head=P(sim)+0xae8,mesh=P(primary),alt=P(fallback),vec=e+0x2b8;
    static void Storage() {
        vector32::Cleanup(0x764cf0,{0x764e4f,0x764f01});
        for (U capacity:{0u,1u,4u,9u}) {
            U items[4]{};
            Check((Call(0x763b10,{0,0,0,0,capacity,P(items)})&255)==1);
            Check(items[1]==items[2] && items[3]-items[1]==8*capacity);
            for (U n=0;n<18;++n) {
                U index=n%4==0?n:(n*5)%(n+1);
                U id=(n+capacity)%4;
                U value[]{id,id?P(records[id]):0};
                U source=n%5==1 ? items[1]+8*(n/2):P(value),out=0;
                Check(Call(0x763ad0,{0,0,0,0,0,P(items)},{P(&out),items[1]+8*index,source})==P(&out));
                Check(out==items[1]+8*index && items[2]==items[1]+8*(n+1));
                std::printf(" %u.",(items[3]-items[1])/8);
                for (U q=items[1];q!=items[2];q+=8) std::printf("%u",Word(q));
                for (U i=1;i<=3;++i) std::printf(".%u",records[i][1]);
            }
            std::puts("");
            if (capacity&1) {
                Call(0x764cd0,{0,items[2]},{items[1]});
                items[2]=items[1];
            }
            Call(0x763b60,{0,0,0,0,P(items)});
            Check(!items[1] && !items[2] && !items[3]);
            for (U i=1;i<=3;++i) Check(records[i][1]==1);
        }
    }
    static void Setup() {
        bvser32::Redirect();
        HookJump(0x5d9300,reinterpret_cast<void*>(&Read));
        for (U i=1;i<=3;++i) records[i][1]=1;
        Storage();
    }
    Driver() {
        vt[17]=P(reinterpret_cast<void*>(Find));
        Word(P(sim)+0x8cc)=P(rules);
        Word(e+0x1a4)=P(sim);
        Word(head)=Word(head+4)=head;
        Unlink();
        Word(mesh+0x84)=Word(alt+0x84)=1;
        for (U i=1;i<=3;++i) Check(records[i][1]==1);
    }
    void Unlink() {
        Word(head)=Word(head+4)=head;
        Word(e+0x60)=Word(e+0x64)=e+0x60;
    }
    ~Driver() {
        Call(0x5fced0,{e+0x70});
        auto buf=Word(vec+4);
        if (buf) {
            Call(0x768350,{buf},{Word(vec+8)});
            Call(0xbbc8a0,{},{buf});
        }
        for (U i=1;i<=3;++i) Check(records[i][1]==1);
    }
    struct Lods {
        U names[10][14]{};
        U count;
        Lods(U mesh,U n,U source) : count(n) {
            for (U i=0;i<n;++i) SetText(P(names[i]),paths[Name(source,i)]);
            Word(mesh+0x64)=P(names);
            Word(mesh+0x68)=Word(mesh+0x6c)=P(names+n);
        }
        ~Lods() { for (U i=0;i<count;++i) Call(0x4034a0,{0,P(names[i])}); }
    };
    void Apply(const char* id,U source,U n,bool useFallback,U mask) {
        Lods a(mesh,n,source),b(alt,3,0430);
        U key[7]{};
        SetText(P(key),id);
        Word(e+0x1d8)=source;
        Word(e+0x2b4)=!!(mask&0x10);
        Call(0x760cc0,{0,e},{P(key),useFallback?alt:0,mask&1,mask});
        std::printf(" %d",Word(e+0x64)!=e+0x60);
        if (mask&0x8000) Call(0x760f00,{0,e},{U(!!(mask&0x4000))});
        Check((Word(head)==head)==(Word(e+0x64)==e+0x60));
        std::printf(" %d%d %d%d %u %d %d",Word(e+0x64)!=e+0x60,Word(e+0x189)&255,
                    Word(e+0x78)==mesh,Word(e+0x78)==alt,Word(e+0x70),
                    int(Word(mesh+0x84)),int(Word(alt+0x84)));
        std::printf(" %d %d",int(Call(0x789450,{e})),int(Call(0x789460,{e})&255));
        for (U i=1;i<=3;++i) std::printf(" %u",records[i][1]);
        std::printf(" %u :",(Word(vec+12)-Word(vec+4))/8);
        for (U p=Word(vec+4);p!=Word(vec+8);p+=8) std::printf("%u",Word(p));
        Call(0x4034a0,{0,P(key)});
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    int rc=meshfixture::Cases<meshfixture::Driver>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0x764f90);
    if (!vector32::captured) std::abort();
    return rc;
}
