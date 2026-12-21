#include "world_input.h"

namespace worldselect {
struct ReleaseTest : Input {
    using Input::Input;
    void Run(const Release& p) {
        VerifyInput(!ui.Run(p.mode?"active=true":"active=false"));
        if (p.observer==1) view.data[0x4c0/4]=~0u;
        if (p.observer==2) view.armies[0]=0;
        Show(Send(p.press,3,32));
        U* previous=widget+0x1f0/4;
        Show(previous[0]);Show(widget[0x154/4]);
        view.data[0x524/4]=p.hover;
        view.data[0x4f4/4]=p.areaSelection;
        Byte(0x18f5634)=p.captured;
        formation[3]=1;
        Show(Send(7,3,p.keys));
        Show(formation[3]&255);
        Show(view.data[0x4f4/4]&255);
        Call(0x9f1f60,{0,P(previous)});
        ShowQueues();
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    std::uint32_t originalName[2]{};
    std::memcpy(originalName,reinterpret_cast<void*>(0xefdd2e),sizeof originalName);
    taskcounts32::Prepare();
    bind32::Entities();
    bind32::Install({});
    Call(0x106a160);
    bind32::CategoryBindings();
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(true);
    Call(0x106b7b0);Call(0x106b7d0);
    Call(0x1066630);
    for (auto start:{0x10863d0,0x10863f0,0x1086410}) Call(start);
    Call(0xb661b0);
    clients::Init();
    HookJump(0x9a5820,reinterpret_cast<void*>(worldselect::Input::Key));
    Call(0x10671e0);
    {
        auto data=worldselect::InputCatalog();
        bind32::EntitiesSession catalog(data.c_str());
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Releases<worldselect::ReleaseTest>(catalog.rules,argc>1?std::atoi(argv[1]):1024);
    }
    Call(0x10a3aa0);Call(0x10a3a90);
    for (auto stop:{0x10b95f0,0x10b95e0,0x10b95d0}) Call(stop);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
