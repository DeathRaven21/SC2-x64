#include "display_options.h"
#include "classic_locale.h"
#include "../displayoptions_fixture.h"

namespace displayopts {
using namespace displayoptions32;
struct Original {
    Aliases aliases;
    Original() {
        for (const auto& g:groups) {
            for (U i=0;i<g.count;++i) Alias(g.At(i).c_str());
            std::putchar('\n');
        }
    }
    ~Original() { aliases.Unwind(); }
    void Query(int argc,const char* const* argv) {
        Word(0x16875a0)=U(argc);
        Word(0x16875a4)=P(argv);
        Flags(Call(0xc9cb40)&255,Call(0xc9cd90)&255);
        stats32::Vector<Text> args{};
        Call(0x40f270,{P(&args)});
        Text seed{};
        stats32::Init(seed,"previous launch setting");
        Call(0x414940,{P(&args)},{P(&seed)});
        stats32::Take(seed);
        for (U fn:{0xc9cb20,0xc9cbb0,0xc9ccb0,0xc9cd20}) {
            Result(Call(fn,{P(&args),0,0,0,P(&args)})&255);
            for (auto* v=args.begin;v!=args.end;++v) Element(v->c_str());
        }
        Call(0x40f410,{0,0,0,0,P(&args)});
    }
};
} // namespace displayopts

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    stats32::PrepareValues();
    // Also execute all eight exit callbacks with the original lists intact.
    { displayoptions32::Aliases complete; }
    return displayopts::Run<displayopts::Original>(argc,argv);
}
