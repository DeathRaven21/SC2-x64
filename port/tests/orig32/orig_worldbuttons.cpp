#include "world_view.h"
#include "../worldbuttons_fixture.h"

namespace worldselect {
struct CheckWorld : Original {
    using Original::Original;
    static void __thiscall Sound(void*,U* name) {
        std::printf("%s ",reinterpret_cast<const char*>(name[1]));
    }
    void Press(const ButtonTest& p) {
        script32::State ui;
        U owner[16]{},audio[8]{};
        owner[0x30/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(owner);
        audio[7]=P(reinterpret_cast<void*>(Sound));
        Word(0x18f0c20)=P(audio);
        view.data[0x28/4]=P(ui.wrapper);
        CheckButton(!ui.Run(buttonScript));
        CheckButton(!ui.Run(p.init.c_str()));
        U cursor[9]{p.valid};
        cursor[6]=p.id;
        auto event=[&](U address) {
            U out[24]{};
            Call(address,{0,P(cursor),0,0,0,P(out)},{p.keys});
            Show(out[0]);Show(out[1]);Show(out[3]&255);Show(out[9]);
            Show(out[21]);Show(out[22]);Show(out[23]);
            Call(0x9f1f60,{0,P(out)});
        };
        event(0xa1ff70);
        event(0xa212d0);
        U key[7]{};
        key[5]=std::strlen(p.command);
        CheckButton(key[5]<16);
        std::memcpy(key+1,p.command,key[5]+1);
        key[6]=15;
        Call(0xc24230,{},{P(controller),P(key),p.button==9});
        event(0xa1ff70);
        event(0xa212d0);
        CheckButton(ui.Top()==0);
        std::printf("%s",blueprint32::Result(ui).c_str());
        Word(0x18ca5d0)=Word(0x18f0c20)=0;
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
        bind32::EntitiesSession catalog(worldselect::records);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Buttons<worldselect::CheckWorld>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    Call(0x10a3aa0);Call(0x10a3a90);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
