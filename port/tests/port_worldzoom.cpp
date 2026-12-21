#include "worldcategory_native.h"
#include "worldzoom_fixture.h"

namespace worldselect {
struct ZoomTest : CategoryTest {
    using CategoryTest::CategoryTest;
    LuaInitGroups groups;
    UserOrderLuaBindings forms{groups,orders};
    void Init(U i) {
        Prepare(i+1);
        groups.user.Apply(ui.Get());
        VerifyInput(!ui.Run(zoomUnits,"@zoom"));
        for (U j=0;j<3;++j) {
            lua_getglobal(ui.Get(),j==0?"a":j==1?"b":"c");
            VerifyInput(units[j].Attach(LuaObject(ui.Get(),-1)));
            lua_pop(ui.Get(),1);
        }
    }
    void Run(const char* script,bool active) {
        input.camera=active ? this : nullptr;
        if (active) input.selection.visibleEntities=[this]{ ++calls;return visible; };
        else input.selection.visibleEntities={};
        VerifyInput(!ui.Run(script,"@zoom"));
        Show(calls);Show(MaskOf(orders.Selected()));
    }
    void Finish() {
        ShowQueues();
        End();
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    struct Handler final : Moho::IConOutputHandler {
        void Output(const char* text) override { std::printf("[%s]",text); }
    } handler;
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    Moho::AddConsoleOutputHandler(handler);
    return RunIdle(argc,argv,worldselect::categoryUnits,[](auto rules,unsigned n) {
        worldselect::ZoomTests<worldselect::ZoomTest>(rules,n);
    });
}
