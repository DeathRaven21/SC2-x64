#include "maui_text.h"
#include "../mauitext_fixture.h"

namespace mauitest {
struct Original : TextRoot {
    void Render(Style style) {
        RenderText(style,0x18ec540,0x1391804,0x9adb80);
        U ref[2]{child,0x18ec540};
        Check(Call(0x9af000,{},{P(ref)})==child);
        Call(0x9ad680,{child,1});
        Call(0x9ad690,{child,0});
        Check(Byte(child+0x156) && !Byte(child+0x157));
        geometry.Word(CallSSE(0x9ad6a0,{child},{P("Slanted")}));
        dump=true;
        Call(0x9ad980,{0,child});
        dump=false;
        U empty=0;
        Call(0x9ad9e0,{child},{P(&empty)});
        geometry.Word(CallSSE(0x9ad6a0,{child},{P("Slanted")}));
        U renderer[2]{};
        Call(0x9adb80,{0,child},{P(renderer),style.i});
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    mauitest::PrepareText();
    unsigned type[20]{};
    Call(0x9ad7b0,{0,0,0,0,P(type)});
    mauitest::Check(type[0]==0x131f4a4);
    int r=mauitest::TextCases<mauitest::Original>(argc,argv);
    mauitest::FinishText();
    return r;
}
