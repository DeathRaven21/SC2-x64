#include "session_storage.h"
#include "game_finder.h"
namespace gamefinder32 {
struct Probes : Original {
    using Original::Original;
    void FilterSet() {
        Original::FilterSet();

        // The standalone data callback can also be constructed unbound.
        U current=self;
        alignas(8) U spare[0xb0/4]{};
        self=P(spare);
        U listener=self+0x98;
        for (U owner:{0u,self}) {
            Check(Call(0xafc370,{owner,listener})==listener);
            Check(Word(listener)==0x13a281c && Word(listener+12)==owner &&
                  Word(listener+16)==0xafa7c0 && B(listener+4)==bool(owner));
            Call(0xafc3b0,{listener});
            Check(!B(listener+4));
        }
        self=current;

        // Build the two temporary pairs like the three filter setters. The
        // owner and first copy are gone before the tree sees the second.
        const U kind=trial->i%3;
        auto key=TextKey(trial->i);
        auto text=kind?std::string{}:TextValue(trial->i);
        U name=NameKey(key.c_str());
        U value[4]={NameKey(text.c_str()),trial->i+12,~1u,kind};
        U first[5]{},second[5]{},result[2]{};
        Check(Call(0xafc490,{0,0,0,0,P(value)},{P(first),P(&name)})==P(first));
        Check(Call(0xafe040,{0,0,0,0,P(first)},{P(second)})==P(second));
        Check(second[0] && first[0]!=second[0] && name!=first[0]);
        Check(!second[1] || (second[1]!=first[1] && first[1]!=value[0]));
        for (U j=2;j<5;++j) Check(second[j]==value[j-1]);
        Call(0xafa350,{P(&name)});
        Call(0xafa350,{P(value)});
        Call(0xafa360,{0,0,0,0,P(first)});
        Check(Call(0xafbe90,{},{self+0x40,P(result),P(second)})==P(result) && B(P(result)+4));
        Call(0xafa380,{0,0,0,0,P(second)});
    }
    void Clear() {
        if (trial->i%2) Call(0xafa1d0,{},{self,NameKey("leftover"),NameKey("release")});
        // Transfer the three live containers to an otherwise unused finder.
        // Unwind that temporary through the out-of-line cleanup entries.
        const U current=self;
        alignas(8) U spare[0xb0/4]{};
        self=P(spare);
        Check(Call(0xaf8f50,{},{self})==self);
        for (U field:{0x40,0x54,0x6c})
            for (U offset:{4,8}) std::swap(Word(self+field+offset),Word(current+field+offset));
        Call(0xafc3b0,{self+0x98});
        Call(0xafc2d0,{self+0x78});
        Call(0xaf90c0,{self+0x6c});
        Call(0xafc000,{self+0x54});
        Call(0xaf9090,{self+0x40});
        for (U field:{0x40,0x54,0x6c}) Check(!Word(self+field+4) && !Word(self+field+8));
        self=current;
        Call(0xafa120,{0,self});
        Original::Clear();
    }
};
} // namespace gamefinder32

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    storage32::Release(0xafd020,0xafd09b,0xafd09f,0xbbc8a0);
    storage32::Release(0xafd130,0xafd1ab,0xafd1af,0xbbc8a0);
    storage32::Blocks(0xafe100,448,1,{0xafc955,0xafd156});
    storage32::Blocks(0xafe1a0,36,1,{0xafd046,0xafd915});
    storage32::Blocks(0xafe260,24,1,{0xafd4c5,0xafdcc5});
    ClassicLocale32 locale;
    gamefinder32::Prepare();
    return gamefinder::Run<gamefinder32::Probes>(argc,argv);
}
