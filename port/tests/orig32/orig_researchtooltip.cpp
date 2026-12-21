#include "statvalues.h"
#include "script_state.h"
#include "../researchtooltip_fixture.h"

namespace tooltip {
using U=unsigned;
struct Original {
    script32::State ui;
    void Script(const std::string& source) {
        if (ui.Run(source.c_str(),"@buff")) {
            std::fprintf(stderr,"%s\n",reinterpret_cast<const char*>(Call(0x41b060,{},{ui.Get(),U(-1)})));
            std::abort();
        }
    }
    void Setup() {
        Call(0xc02e30,{},{0x18f473c});
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
        Script(script);
        Script("doscript('/lua/user/ResearchBuffAccess.lua')");
    }
    ~Original() { Call(0xbf84d0,{},{0x18f473c}); }
    std::string Expand(const std::string& text) {
        stats32::Text input{},result{};
        stats32::Init(input,text.c_str());
        U words[7];
        std::memcpy(words,&input,sizeof(words));
        Call(0xc016d0,{},{P(&result),words[0],words[1],words[2],words[3],words[4],words[5],words[6]});
        if (ui.Top()) std::abort();
        return stats32::Take(result);
    }
};
} // namespace tooltip

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    stats32::PrepareValues(true);
    Call(0x1091590);
    return tooltip::Run<tooltip::Original>(argc,argv);
}
