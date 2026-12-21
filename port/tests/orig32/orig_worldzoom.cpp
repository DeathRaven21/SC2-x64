#include "world_category.h"
#include "../worldzoom_fixture.h"

namespace worldselect {
struct ZoomTest : CategoryTest {
    using CategoryTest::CategoryTest;
    void Init(U i) {
        Prepare(i+1);
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
        VerifyInput(!ui.Run(zoomUnits));
        for (U j=0;j<3;++j) orders32::Attach(ui,units[j],j==0?"a":j==1?"b":"c");
        VerifyInput(ui.Top()==1);
        Call(0x426690,{},{ui.Get(),1});
    }
    void Run(const char* script,bool active) {
        registry.Bind(camera,active);
        VerifyInput(!ui.Run(script));
        Show(camera[1]);Show(MaskOf(Selection()));
    }
    void Finish() {
        ShowQueues();
        for (auto& unit:units) orders32::Detach(unit);
        End();
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::categoryUnits,[](auto rules,unsigned n) {
        console32::PrepareOutput();
        Call(0x417a30);Call(0x420030);
        console32::Handler handler(0,[](uint32_t,const char* text){ std::printf("[%s]",text); });
        handler.Add();
        Call(0x1091c20);Call(0x1091c00);Call(0xc104e0);
        for (auto init:{0x1091bb0,0x1091bc0,0x1091bd0,0x1091be0}) Call(init);
        worldselect::ZoomTests<worldselect::ZoomTest>(rules,n);
        Call(0xc10750);
        handler.Remove();
        console32::FinishCommands();
    });
}
