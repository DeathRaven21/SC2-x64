#include "mauitext_native.h"
#include "mauitext_fixture.h"

namespace mauitest {
struct Native : TextRoot {
    void Render(Style style) {
        RenderText(style);
        auto& t=View();
        t.mCenterX=true;
        t.mCenterY=false;
        geometry.Word(Bits(t.GetStringAdvance("Slanted")));
        dump=true;
        t.Dump();
        dump=false;
        t.SetFont({});
        geometry.Word(Bits(t.GetStringAdvance("Slanted")));
        Target renderer;
        t.Draw(renderer,style.i);
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    mauitest::Sink sink;
    gpg::GetLogBuffer()->AddTarget(&sink);
    return mauitest::TextCases<mauitest::Native>(argc,argv);
}
