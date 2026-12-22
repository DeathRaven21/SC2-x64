#include "blueprint.h"
#include "diskwatch_probe.h"
#include "height_map.h"
#include "statvalues.h"
#include "taskcounts.h"
#include "../wldplayer_fixture.h"

namespace wldplayer {
using bvser32::Word;
static U menu;
static U __cdecl User() { return menu; }
static U __thiscall NotLoad(U) { return 0; }
struct Original {
    script32::State ui,world;
    static inline bool released=false;
    static void __thiscall LastWeak(U) { released=true; }
    static void Cleanup() {
        for (U address:{0xa89070,0xa890a0,0xa890d0,0xa89100,0xa89130,
                        0xa891a0,0xa891c0,0xa891e0,0xa89200,0xa89220}) {
            U a[2],b[2],c[2];
            a[0]=P(c);a[1]=P(b);
            b[0]=P(a);b[1]=P(c);
            c[0]=P(b);c[1]=P(a);
            for (int repeat=0;repeat<2;++repeat) {
                Call(address,{P(b)});
                Check(a[1]==P(c) && c[0]==P(a) && b[0]==P(b) && b[1]==P(b));
            }
        }
        U tree[3]{},item[]{2,0},inserted[2]{};
        Call(0xa8f910,{0,0,0,0,P(tree)});
        Call(0xa8f990,{P(tree)},{P(inserted),P(item)});
        Check(tree[2]==1);
        Call(0xa89150,{P(tree)});
        Check(!tree[1] && !tree[2]);
        U table[]{0,0,P(reinterpret_cast<void*>(LastWeak))};
        U control[]{P(table),0,2},link[]{0,0};
        Call(0xa89180,{P(link)});
        link[1]=P(control);
        Call(0xa89180,{P(link)});
        Check(control[2]==1 && !released);
        Call(0xa89180,{P(link)});
        Check(!control[2] && released);
    }
    Original() {
        Cleanup();
        menu=P(ui.wrapper);
        HookJump(0xac1100,reinterpret_cast<void*>(User));
        Word(0x193560c)=0;
    }
    ~Original() {
        Call(0x10baa30);
        Word(0x18ca5bc)=Word(0x18ca5c0)=0;
    }
    void Session(Case c) {
        blueprint32::Run(ui,shared);
        blueprint32::Run(world,game);
        blueprint32::Run(world,c.Scenario());
        U object[5]{},launch[16]{},slots[3]{},info[0xa0/4]{},armies[9*8]{},source[9]{};
        U holder[16]{},terrain[2]{},map[0x1540/4]{};
        terrain32::Map elevation(c.Width(),c.Height());
        c.SetMap(elevation);
        holder[0x34/4]=P(terrain);
        terrain[1]=P(map);
        map[0]=P(&elevation);
        stats32::Init(*reinterpret_cast<stats32::Text*>(launch),"WorldSession");
        launch[0x1c/4]=P(info);
        launch[0x24/4]=U(c.Flag24())|(U(c.Replay())<<8)|(U(c.Flag26())<<16);
        launch[0x30/4]=c.Index();
        slots[2]=P(reinterpret_cast<void*>(NotLoad));
        info[0]=P(slots);
        blueprint32::Get(P(world.wrapper),object,"template");
        U encoded=P(info)+0x28;
        Check(Call(0x509eb0,{},{encoded,P(object)})==encoded);
        blueprint32::Release(object);
        info[0x48/4]=P(armies);
        info[0x4c/4]=info[0x50/4]=P(armies)+c.Armies()*32;
        source[0]=c.Index();
        stats32::Init(*reinterpret_cast<stats32::Text*>(source+1),"SessionSource");
        info[0x58/4]=P(source);
        info[0x5c/4]=info[0x60/4]=P(source)+36;
        info[0x68/4]=c.Focus();
        info[0x88/4]=c.Flag88();
        info[0x98/4]=c.Bets();
        U script=P(world.wrapper),rules=P(&slots),mapOwner=P(holder);
        Check(watch32::Empty());
        U session=Call(0xa8d5f0,{0,0,0,0,P(launch)},{P(&script),P(&rules),P(&mapOwner)});
        Check(session && session==Word(0x18ca63c) && !script && !rules && !mapOwner);
        Check(Word(session+0x28)==P(world.wrapper) && Word(session+0x2c)==world.wrapper[5]);
        Check(Word(session+0x30)==P(slots) && Word(session+0x34)==P(holder));
        Check(Word(0x18ca5bc)==P(slots) && Word(0x18ca5c0)==P(holder));
        Check(!watch32::Empty() && taskcounts32::Count(0x4f5660)==1);
        auto* record=reinterpret_cast<U*>(Word(session+0x4ac));
        Check(Word(session+0x4b0)==P(record)+36 && record[0]==c.Index());
        Check(std::string(reinterpret_cast<stats32::Text*>(record+1)->c_str())=="SessionSource");
        blueprint32::Set(world.Get(),reinterpret_cast<U*>(session+0x460),"scenario");
        blueprint32::Run(ui,summarize);
        blueprint32::Run(world,inspect);
        Describe((Word(session+0x40c)-Word(session+0x408))/4,Word(session+0x4b8),
                 Word(session+0x4bc),Word(session+0x4c0),Word(session+0x4c4),
                 reinterpret_cast<void*>(session+0x510),blueprint32::Result(ui),blueprint32::Result(world));
        Check((Word(session+0x530)&0xffff)==0x100+c.Flag88());
        Check((Word(session+0x4a4)&255)==c.Bets());
        // The fixture owns these three objects. The session still owns the
        // live task stage, command databases, spatial tree and vision pool.
        Word(session+0x28)=Word(session+0x30)=Word(session+0x34)=0;
        Call(0xa8d670);
        world.wrapper[5]=0;
        Check(!Word(0x18ca63c) && watch32::Empty() && !taskcounts32::Count(0x4f5660));
        Call(0x4034a0,{0,P(source+1)});
        Call(0x4034a0,{0,encoded});
        Call(0x4034a0,{0,P(launch)});
    }
};
} // namespace wldplayer

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    stats32::PrepareValues(true);
    watch32::Install();
    bvser32::Redirect();
    HookJump(0x47b920,reinterpret_cast<void*>(blueprint32::Once));
    return wldplayer::Run<wldplayer::Original>(argc,argv);
}
