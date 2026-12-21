#include "world_view.h"

namespace worldselect {
struct Check : Original {
    using Original::Original;
    void Query() {
        U input=Selection();
        Show(Mask(input));
        Show(Call(0xc1d240,{},{input,view.Address()})&255);
        for (U split:{0xc1da90,0xc1dcd0,0xc1dfe0,0xc1e120}) {
            Selected first,second;
            Call(split,{view.Address()},{input,first.Address(),second.Address()});
            Show(Mask(first.Address()));Show(Mask(second.Address()));
        }
        Show(Call(0xc28780,{},{P(controller)})&255);
        controller[0x8e0/4]=0x100;
        Show(Call(0xc28780,{},{P(controller)})&255);
        auto prev=units[0].data[0x28c/4];
        units[0].data[0x28c/4]=7;
        Show(Call(0xc28780,{},{P(controller)})&255);
        view.data[0x510/4]=0x41bc0000; // 23.5
        Show(Call(0xc28780,{},{P(controller)})&255);
        view.data[0x510/4]=0x41b40000; // 22.5
        units[0].data[0x28c/4]=prev;
        for (bool clear:{false,true}) {
            float pos[3]{};
            Show(Call(0xc1d4d0,{},{input,P(pos),clear})&255);Point(pos);
        }
        float pos[3]{};
        Show(Call(0xc1d760,{},{input,P(pos)})&255);Point(pos);
        for (U id=42;id<=46;++id) Show(Call(0xc1d960,{P(&id),view.Address()})&255);
        for (U i=0;i<4;++i) {
            U bp=Word(commands[i]+0xcc);
            for (float delta:{0.f,0.4f,2.5f}) {
                float point[]{32.5f+i+delta,-1,48.75f+i};
                U bits[3]{};
                std::memcpy(bits,point,sizeof(bits));
                U hit=Call(0xc1e200,{input},{bits[0],bits[1],bits[2],bp});
                Show(hit?Word(hit+0xb0):~0u);
            }
        }
        for (U cmd:commands) Show(Call(0xa1e6d0,{},{input,cmd})&255);
        if (Call(0xa1e6d0,{},{input,commands[1]})&255)
            Call(0xc1d360,{},{input,commands[1]});
        for (U cmd:commands) Show(Call(0xaa6880,{0,0,0,0,0,cmd}));
        Call(0xc1db90,{},{input,view.Address()});
        Show(Mask(input));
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
    Call(0xb661b0);
    clients::Init();
    Call(0x10671e0);
    {
        bind32::EntitiesSession catalog(worldselect::records);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Run<worldselect::Check>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    entitytest::Shutdown();
}
