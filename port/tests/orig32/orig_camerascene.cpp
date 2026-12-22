#include "camera_focus.h"
#include "spatialtree.h"
#include "../camerascene_fixture.h"

namespace camfocus {
static int __stdcall Cinematic(U) { return 0; }
struct Scene : Driver {
    U db=P(session)+0x68;
    U second[0x200/4]{},armies[2]{P(army),P(second)};
    U viewClock[2]{P(&clockSlot)};
    U items[count][0x1c0/4]{},links[count][2]{};
    float now;
    void SetGameTime() {
        session[0x474/4]=U(int(now));
        session[0x47c/4]=Bits(now-int(now));
    }
    Scene(const Trial& t,terrain32::Map& h) : Driver(t,h),now(t.Time()) {
        Flag(0x18ca540,false);
        Flag(c+0x10e5,true);
        Flag(c+0x10e6,true);
        Word(c+0xcd4)=Bits(1.f);
        session[0x408/4]=P(armies);
        Word(c+0xc3c)=t.n&1;
        Word(c+0xc44)=P(viewClock);
        viewClock[1]=Word(c+0xc48)=Bits(now);
        if (t.n%4==3) {
            viewClock[0]=0x1394008;
            SetGameTime();
            Word(c+0xc48)=Bits(float(CallF(0x9b97b0,{0,P(viewClock)})));
        }
        for (U offset:{0xce8,0xe38,0xf88}) {
            U base=c+offset;
            Word(base)=Word(base+4)=Word(base+12)=base+16;
            Word(base+8)=base+16+40*8;
        }
        Call(0x532a30,{},{db});
        Call(0x532bf0,{0,side,0,0,db},{side});
        for (U p=Word(db+4);p!=Word(db+8);p+=4)
            if (Word(p)) tree::Original::InitMasks(tree::Ptr(Word(p)));
    }
    ~Scene() {
        for (auto& link:links) if (link[0]) Call(0x5328a0,{P(link)});
        Call(0x9bb5b0,{0,c},{Bits(1.f)});
        Call(0x532ae0,{},{db});
    }
    void Attach(U j,U owner,bool unit,bool dead,U mask,const Box& b) {
        U e=P(items[j]);
        Word(e)=unit ? 0x13a094c : 0x139f18c;
        Word(e+0x180)=owner==noArmy ? 0 : armies[owner];
        Word(e+0x1a8)=owner<<20|j;
        Flag(e+0x15d,dead);
        Call(0x532830,{mask|owner,e,0,0,P(links[j])},{db,P(&b)});
    }
    void Expire(U j) {
        Call(0x5328a0,{P(links[j])});
        U& first=items[j][2];
        while (first) {
            U link=first;
            first=Word(link+4);
            Word(link)=Word(link+4)=0;
        }
    }
    void Kill(U j) { Flag(P(items[j])+0x15d,true); }
    void Range(float range) { Word(c+0xb74)=Bits(range); }
    U Show(U getter) {
        U base=Call(getter,{0,c}),live=0;
        Print((Word(base+4)-Word(base))/8);
        for (U p=Word(base);p<Word(base+4);p+=8) {
            live+=Word(p)!=0;
            Print(Word(p)?Word(Word(p)-8+0x1a8):~0u);
        }
        return live;
    }
    void Frame(float elapsed,U focus,bool present) {
        now+=elapsed;
        Word(0x18ca63c)=present?P(session):0;
        session[0x4c0/4]=focus;
        SetGameTime();
        clock[1]=viewClock[1]=Bits(now);
        U registry[]{0,P(&c),P(&c)+4,P(&c)+4};
        Call(0x9c1260,{},{P(registry),Bits(.375f),Bits(Word(c+0xc3c) ? .0625f : elapsed)});
        Print(Word(c+0xc48));Print(Word(c+0xce0));Print(Word(c+0xce4));
        Print(Word(c+0xcd4));Print(float(CallF(0x9ba560,{0,c})));Print(eye->pose);
        U live=Show(0x9bb900);
        Show(0x9bb910);Show(0x9bb920);Print(live);
    }
};
} // namespace camfocus

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll?GetProcAddress(dll,"D3DXMatrixMultiply"):nullptr;
    auto inverse=dll?GetProcAddress(dll,"D3DXMatrixInverse"):nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    camera32::Camera::defaultLOD=1;
    camera32::Camera::fpsFov=75;
    for (unsigned f:{0x10671e0,0x10647a0,0x106c0c0,0x106c0a0,0x1098040,0x1098090,0x1098220,0x1088210,0x10881f0}) Call(f);
    HookJump(0x9baab0,reinterpret_cast<void*>(&camfocus::Cinematic));
    bvser32::Word(0x18ca540)=0;
    bvser32::Word(0x18ca54c)=0;
    int rc=camfocus::Run<terrain32::Map>(argc,argv,[](const auto& t,auto& map) {
        camfocus::Scene d(t,map);
        camfocus::Updates(d,t);
    });
    FreeLibrary(dll);
    return rc;
}
