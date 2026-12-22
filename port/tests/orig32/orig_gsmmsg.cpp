#include "gsm_message.h"
#include "../gsmmsg_fixture.h"

namespace gsmplayer {
static void Trial(U i) {
    anires::sequence=i;
    Record p;
    Transfer(P(&p),i,false);
    Word(P(&p)+8)=i&1;
    Word(P(&p)+0x3c)=(i>>1)&1;
    for (U offset:{0x40,0x78}) {
        auto text=PacketString(i,offset);
        Call(0x405770,{0,P(&p)+offset},{P(text.data()),U(text.size())});
    }
    auto& map=*reinterpret_cast<sti32::strings::RawMap*>(P(&p)+0x94);
    for (auto& pair:Metadata(i)) sti32::strings::Insert(map,pair,true);

    Message message(0x48);
    MessageStream out(message,false);
    out.Write(P(&p));
    Call(0xb83460,{0,P(&out)},{0x78});
    Dump(message.start,message.Size());

    MessageStream in(message,true);
    ReadPlayer copy(in);
    Check(in.readPos+1==in.readEnd && *in.readPos==0x78);
    Check(Word(P(&copy)+0x14)==~0u && sti32::strings::Text(P(&copy)+0x5c)=="Uninitialized");
    Message mirror(0x48);
    MessageStream back(mirror,false);
    back.Write(P(&copy));
    Dump(mirror.start,mirror.Size());
}
} // namespace gsmplayer

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    unsigned n=argc>1?std::atoi(argv[1]):512;
    for (unsigned i=0;i<n;++i) gsmplayer::Trial(i);
}
