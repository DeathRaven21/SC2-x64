#include "steam_owner.h"
#include "gsm_game.h"
#include "../steamchoose_fixture.h"

namespace steamchoose32 {
using namespace steamowner32;
using steamchoose::Case;
inline void Entry(U g) {
    Case::Entry(Id(Word(g))|(Id(Word(g+4))<<32),Word(g+0x20),sti32::strings::Text(g+0x84));
}
struct Original : Runtime {
    Case& c;
    explicit Original(Case& data):Runtime(data),c(data) {}
    void Exercise() {
        U list=platform+0x584,head=Word(list+4);
        Check(!Word(list+8) && Word(head)==head && Word(head+4)==head);
        Word(platform+4)=c.ranked()?2:1;
        Word(platform+0x20)=c.rating();
        float range=c.range();
        std::memcpy(reinterpret_cast<void*>(platform+0x38),&range,4);
        Word(platform+0x35c)=U(c.local());
        Word(platform+0x360)=U(c.local()>>32);
        for (U i=0;i<c.count();++i) {
            gsmgame::Record game;
            U p=P(&game);
            Id lobby=c.lobby(i);
            std::memcpy(&game.fields[0],&lobby,8);
            if (i%2) gsmgame::Player(p,i,c.index*11+i);
            auto name=c.name(i);
            Call(0x405770,{0,p+0x84},{P(name.data()),U(name.size())});
            float data[3]{};
            c.values(i,data[0],data[1],data[2]);
            std::memcpy(reinterpret_cast<void*>(p+0x1a8),data,12);
            U tail=Word(head+4);
            U entry=Call(0xafd130,{},{head,tail,p});
            Call(0xafd1d0,{0,list});
            Word(head+4)=entry;
            Word(tail)=entry;
            if (c.reject(i)) {
                U out[2]{};
                Check(Call(0xafc120,{P(&lobby),0,0,0,P(out)},{platform+0x220})==P(out));
            }
        }
        for (U k=0;k<3;++k) {
            Word(platform+0x24)=9;
            Call(c.ranked()?0xb00b60:0xb00d00,{0,0,0,0,platform});
            Case::Result(Word(platform+0x24),Word(list+8));
            Entry(platform+0x40);
            U n=0;
            for (U p=Word(head);p!=head;p=Word(p)) {
                Check(n++<c.count());
                Entry(p+8);
            }
            Check(n==Word(list+8));
        }
        U next=0;
        Check(Call(0xb0bd30,{0,0,0,0,0,list},{P(&next),head})==P(&next));
        Check(next==Word(head));
        if (next!=head) {
            U expected=Word(next);
            Call(0xb0bd30,{0,0,0,0,0,list},{P(&next),next});
            Check(next==expected && Word(head)==next);
        }
        Case::Result(Word(platform+0x24),Word(list+8));
    }
};
} // namespace steamchoose32
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    steamowner32::Prepare();
    return steamchoose::Run<steamchoose32::Original>(argc,argv);
}
