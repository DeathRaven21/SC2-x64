#include "worldinput_native.h"
#include "worldpad_fixture.h"

namespace worldselect {
struct Camera : WorldCamera {
    float distance=0;
    float Distance() const override { return distance; }
    void Orbit(float,float) override { VerifyInput(false); }
    void Adjust(float) override { VerifyInput(false); }
    void Pan(float,float) override { VerifyInput(false); }
    void Reset() override { std::printf(" R"); }
    void SetPointer(float,float) override { VerifyInput(false); }
    void Zoom(float) override { VerifyInput(false); }
    void SetStickStrength(float) override { VerifyInput(false); }
    void CapturePointer(bool) override { VerifyInput(false); }
};
struct PadTest : Input {
    using Input::Input;
    void Run(const PadPlan& p) {
        VerifyInput(!ui.Run(padScript,"@pad"));
        VerifyInput(!ui.Run(p.init.c_str(),"@mode"));
        auto& pad=input.pad;
        auto& stick=input.stick;
        services.controller=true;
        services.sound=[](const char* name) { std::printf("sound/%s ",name); };
        pad.command=[](const char* name) { std::printf("cmd/%s ",name); };
        pad.rotationChanged=[](bool enabled) {Show(220);Show(enabled);};
        pad.holdRightShoulder=[](bool down) {Show(221);Show(down);};
        pad.acceptOverlay=[] { Show(222); };
        pad.cycleGroup=[&] { Show(223);return p.group; };
        pad.shortcut=[&](U slot,const char* key,U common) { return p.Shortcut(slot,key,common); };
        input.cancelArea=[] { Show(224); };
        input.capture=[](auto kind,const auto&,const auto&) { Show(225+U(kind)); };
        Camera camera;
        input.camera=&camera;
        pad.expandSelection=[] { Show(240); };
        pad.releaseShoulder=[] { Show(241); };
        pad.suppressShoulder=p.cue;
        if (p.button==2 && p.style==5) point.target.Set(units+1);
        if (p.button==2 && p.style==4) point.hoveredCommand=42;
        pad.firstBlock=p.first;pad.secondBlock=p.second;pad.thirdBlock=p.third;
        pad.secondActive=p.secondOn;pad.thirdActive=p.thirdOn;
        pad.overlayVisible=p.visible;pad.overlaySuppressed=p.suppressed;pad.overlayAccept=p.accept;
        if (p.cue) pad.cue="confirm";
        stick.rightTrigger=p.right;stick.armed=p.armed;stick.rotate=p.rotation;
        for (U j=0;j<3;++j) units[j].mUnitVariable.mAttributes.mCommandCaps=ERuleBPUnitCommandCaps(p.caps[j]);
        world.mCheckPath=true;
        point.position=view.cursor;
        Show(Send(13,0,p.mods,p.button));
        Show(stick.armed);
        if (p.button>=2 && p.button<=5) {
            const UserWorldInput::Button* buttons[]{&input.accept,&input.cancel,&input.action,&input.select};
            auto& b=*buttons[p.button-2];
            Show(b.last);Show(b.event.kind);Show(b.event.action);
        }
        Show(Send(15,0,p.mods,p.button));
        Show(Send(14,0,p.mods,p.button));
        point.target.Set(nullptr);
        point.hoveredCommand=~0u;
        if (p.button==2 && p.target) {
            if (!p.match) units[0].mId.value|=1u<<20;
            point.target.Set(units);
        }
        if (p.button==2 && p.area) input.areaSelection=true;
        if (p.button==4 && p.area) pad.areaMode=2;
        Show(Send(16,0,p.mods,p.button));
        units[0].mId.value=12;
        Show(stick.rotate);Show(input.mouse.inside);
        Show(Mask(orders.Selected()));
        ShowQueues();
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    Moho::MAUI_RegisterEventTypes();
    Moho::UNITCOMMAND_RegisterEnums();
    Moho::STI_RegisterStates();
    Moho::UserUnit::RegisterReflection();
    bindtest::Entities host;
    auto data=worldselect::InputCatalog();
    bindtest::EntitiesSession catalog(data.c_str());
    catalog.Publish();
    worldselect::PadTests<worldselect::PadTest>(catalog.rules.get(),argc>1?std::atoi(argv[1]):2048);
}
