#include "gsm_game.h"
#include "gsm_message.h"
#include "../gsmgamewire_fixture.h"

namespace gsmgamewire {
using bvser32::Word;
using gsmplayer::Message;
using gsmplayer::MessageStream;
void String(U address,const std::string& s) {
    Call(0x405770,{0,address},{P(s.data()),U(s.size())});
}
void Trial(U i) {
    anires::sequence=i;
    gsmgame::Record game;
    U adapter[5]={0,0,0,0,i%5};
    Settings(i,[&](U offset,auto value,auto) {
        if constexpr (std::is_same_v<decltype(value),std::string>) String(P(&game)+offset,value);
        else std::memcpy(reinterpret_cast<void*>(P(&game)+offset),&value,sizeof(value));
    });
    for (auto [key,j]:gsmgame::Entries(i)) {
        gsmgame::PlayerPair pair{key,{}};
        U data=P(&pair.data);
        gsmplayer::Transfer(data,j,false);
        Word(data+8)=j&1;
        Word(data+0x3c)=(j>>1)&1;
        *reinterpret_cast<unsigned char*>(data+0x28)=Slot(j);
        String(data+0x40,gsmplayer::PacketString(j,0x40));
        String(data+0x78,gsmplayer::PacketString(j,0x78));
        auto& map=*reinterpret_cast<sti32::strings::RawMap*>(data+0x94);
        for (auto& item:gsmplayer::Metadata(j)) sti32::strings::Insert(map,item,true);
        U out[2]{};
        Check(Call(0xadd560,{P(&game)+0x18,0,0,0,P(out)},{P(&pair)})==P(out));
        Check(out[0] && (out[1]&255));
    }
    for (auto& key:Options(i)) gsmgame::Option(P(&game),key);
    Message message(0x4f);
    MessageStream output(message,false);
    Call(0xaecd50,{P(&game)},{P(adapter),P(&output)});
    Call(0xb83460,{0,P(&output)},{0x78});
    Dump(message.start,message.Size());
    MessageStream input(message,true);
    U ref=P(&input),copy[0x1b8/4]{};
    Check(Call(0xaed770,{},{P(adapter),P(copy),P(&ref)})==P(copy));
    Check(input.readPos+1==input.readEnd && *input.readPos==0x78);
    unsigned long long omitted;
    std::memcpy(&omitted,copy+0x38/4,8);
    Keys(copy[0x20/4],omitted);
    U end=copy[0x1c/4];
    for (U it=Word(end);it!=end;Call(0xa7c7d0,{0,0,P(&it)})) {
        Check((Word(it+12)&255)==(Word(it+16+0x28)&255));
        std::printf(" %u",Word(it+12)&255);
    }
    std::puts("");
    Message mirror(0x4f);
    MessageStream back(mirror,false);
    Call(0xaecd50,{P(copy)},{P(adapter),P(&back)});
    Dump(mirror.start,mirror.Size());
    Call(0xa77ab0,{},{P(copy)});
}
} // namespace gsmgamewire
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    unsigned n=argc>1 ? std::atoi(argv[1]):512;
    for (unsigned i=0;i<n;++i) gsmgamewire::Trial(i);
}
