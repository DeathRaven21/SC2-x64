#include "world_view.h"
#include "../worldevents_fixture.h"

namespace worldselect {
struct CheckWorld : Original {
    using Original::Original;
    void Cursor(const U* data) {
        Show(data[0]&255u);
        for (int i=1;i<4;++i) Show(data[i]);
        Show(data[4]?Word(data[4]+0x1a0):0);
        Show(data[6]);
        for (int i=7;i<9;++i) {
            float f;
            std::memcpy(&f,data+i,4);
            Show(unsigned(f));
        }
    }
    void Event(const U* data) {
        Show(data[0]);Show(data[1]);Show(data[2]?Word(data[2]+0x5c)+1:0);
        Cursor(data+3);Cursor(data+12);
        Show(data[21]);Show(data[22]);Show(data[23]);
    }
    void ClickEvents(const Click& c) {
        script32::State ui;
        U owner[16]{};
        owner[0x30/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(owner);
        view.data[0x4c0/4]=c.army==1?~0u:0;
        if (c.army==2) view.armies[0]=0;
        CheckClick(!ui.Run(modes));
        CheckClick(!ui.Run(("code="+std::to_string(c.code)).c_str()));
        for (U j=0;j<3;++j) units[j].data[0x668/4]=c.caps[j];
        formation[0x38/4]=c.count?c.index%c.count:~0u;
        formation[0x40/4]=c.count;formation[0x58/4]=0x3f000000;
        Call(0xa36a30,{0,P(formation)});
        Show(formation[0x38/4]);Show(formation[0x58/4]==0);
        U cursor[9]{c.valid},blank[9]{};
        std::memcpy(cursor+1,c.point,12);
        std::memcpy(cursor+7,c.feedback,8);
        cursor[6]=c.id;blank[6]=~0u;
        if (c.target<3) {
            auto& u=units[c.target];
            cursor[4]=u.Address()+8;
            cursor[5]=u.data[2];
            u.data[2]=P(cursor+4);
        }
        U initial[24]{},first[24]{},second[24]{},copy[24]{};
        U constructors[]{0xa1da50,0xa1f6e0,0xa1fc10};
        Call(constructors[c.index%3],{0,P(cursor),0,0,P(initial)},{c.keys});
        Event(initial);
        Call(0xa1f730,{0,view.Address()},{P(first),P(cursor),c.keys});
        Call(0xa1fc60,{0,view.Address()},{P(second),P(cursor),c.keys});
        Event(first);Event(second);
        Call(0x9c0c80,{P(initial+12),0,0,0,P(cursor)});
        initial[23]=c.index;
        Call(0xa1f6a0,{0,0,0,0,P(copy),P(initial)});
        Call(0xc241e0,{0,0,0,0,0,P(first)},{P(copy)});
        Event(first);
        Call(0xc241e0,{0,0,0,0,0,P(second)},{P(initial)});
        Call(0x9c0c80,{P(second+12),0,0,0,P(blank)});
        Event(second);
        for (auto* event:{copy,initial,second,first}) Call(0x9f1f60,{0,P(event)});
        Call(0x659980,{0,P(cursor+3)});
        CheckClick(ui.Top()==0);
        std::printf("%s",blueprint32::Result(ui).c_str());
        Word(0x18ca5d0)=0;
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
    Call(0xb661b0);
    clients::Init();
    Call(0x10671e0);
    {
        auto data=worldselect::CursorCatalog();
        bind32::EntitiesSession catalog(data.c_str());
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Clicks<worldselect::CheckWorld>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    Call(0x10a3aa0);Call(0x10a3a90);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
