#include "world_camera.h"
#include "../worldexpand_fixture.h"

namespace worldselect {
struct ExpandTest : Click {
    using Click::Click;
    CameraRegistry registry;
    U repeated[248]{};
    void Configure(U i) {
        if (!i) {
            Word(0x18ca654)=P(ui.wrapper);
            Word(0x18ca63c)=0;
            console32::ExecuteCommand(expandName);
            Word(0x18ca63c)=view.Address();
            Word(0x18ca654)=0;
        }
        if (i%17) return;
        camera[2]=camera[3]=P(repeated);
        for (U j=0;j<124;++j) Include(j%13 ? units[j%3].Address():0);
    }
    void Expand(bool named,bool pad,bool event) {
        registry.Bind(camera,named);
        Byte(0x18ca540)=pad;
        if (event) Show(Send(14,0,0,2));
        else console32::ExecuteCommand(expandName);
        Show(camera[1]);
        U mask=0,head=Word(Selection()+4);
        for (U pos=Word(head);pos!=head;Call(0x74dd60,{0,0,P(&pos)}))
            for (U j=0;j<3;++j) if (Word(pos+16)==units[j].Address()+8) mask|=1u<<j;
        Show(mask);
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::clickUnits,[](auto rules,unsigned n) {
        console32::PrepareOutput();
        Call(0x417a30);Call(0x420030);
        console32::Handler handler(0,[](uint32_t,const char* text){ std::printf("[%s]",text); });
        handler.Add();
        Call(0x1091b50);
        auto* cmd=console32::FindCommand(worldselect::expandName);
        worldselect::VerifyInput(cmd);
        std::printf("%s %s\n",cmd->name,cmd->help);
        worldselect::ExpandTests<worldselect::ExpandTest>(rules,n);
        Call(0x10c0130);
        worldselect::VerifyInput(!console32::FindCommand(worldselect::expandName));
        handler.Remove();
        console32::FinishCommands();
    });
}
