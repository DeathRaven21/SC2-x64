#include "maui_textures.h"
#include "../mauibitmaplua_fixture.h"

namespace mauitest {
using namespace maui32;
struct Original : TextureState {
    void Trace() {
        U c=FirstChild();
        Check(Word(c)==0x138cb7c);
        U name=Word(c+0x1b8)<16?c+0x1a4:Word(c+0x1a4);
        std::printf(" %d %08x %08x/%08x/%08x/%08x %d%d%d%d%d %s",int(Word(c+0x188)),Word(c+0x180),
            Word(c+0x168),Word(c+0x16c),Word(c+0x170),Word(c+0x174),
            Byte(c+0x17d),Byte(c+0x17c),Byte(c+0x184),Byte(c+0x185),Byte(c+0x1bc),
            reinterpret_cast<const char*>(name));
        for (U p=Word(c+0x194);p<Word(c+0x198);p+=4) std::printf(" %d",int(Word(p)));
        for (U p=Word(c+0x134);p<Word(c+0x138);p+=20) {
            U t=Word(p);
            std::printf(" %u/%u/%u/%08x",Word(t+12),Word(t+16),Word(t+20),Word(t+12)==2?Word(t+32):0u);
        }
    }
};
} // namespace mauitest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::PrepareTextures();
    for (unsigned fn:{0x9809c0,0x10859a0,0x10859c0,0x10859e0}) Call(fn);
    for (unsigned fn=0x1085a00;fn<=0x1085b40;fn+=16) Call(fn);
    Call(0xb661b0);
    int status=mauitest::Cases<mauitest::Original>(argc,argv);
    Call(0x10b9320);
    maui32::FinishTextures();
    return status;
}
