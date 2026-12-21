#include "researchtooltip_fixture.h"
#include "../src/moho/ResearchTooltip.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include "lua.h"
}

namespace tooltip {
struct Native {
    Moho::ScriptState ui;
    Moho::ResearchTooltip tooltip{ui.Get()};
    void Script(const std::string& source) {
        if (ui.Run(source.c_str(),"@buff")) std::abort();
    }
    void Setup() {
        Script(script);
        tooltip.Load();
    }
    std::string Expand(const std::string& text) {
        auto result=tooltip.Expand(text);
        if (lua_gettop(ui.Get())) std::abort();
        return result;
    }
};
} // namespace tooltip
int main(int argc,char** argv) { return tooltip::Run<tooltip::Native>(argc,argv); }
