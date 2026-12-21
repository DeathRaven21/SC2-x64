#include "../src/moho/SelectionStyle.h"
#include "../src/moho/ScriptState.h"
#include "selectstyle_fixture.h"
extern "C" {
#include <lua.h>
}

int main(int argc,char** argv) {
    using namespace selectstyle;
    Moho::ScriptState vm;
    Moho::draw::SelectionStyle style;
    style.params.extraHighlight=false;
    return Run(argc,argv,[&](const std::string& code) {
        if (vm.Run(code,"@indicator")) std::abort();
        style.Load(vm.Get());
        if (lua_gettop(vm.Get())) std::abort();
        const auto& p=style.params;
        Print(p.sizeFudge);Print(p.heightFudge);Print(p.unitScale);
        Print(p.color);Print(p.minPixels);Print(p.bracketSize);
        Print(U(p.circular));Print(p.rotateSpeed);Print(p.highlightScale);Print(U(p.extraHighlight));
        std::printf("%s",style.technique.c_str());
    });
}