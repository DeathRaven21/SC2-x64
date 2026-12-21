#include "world_snapshot.h"
#include "console.h"
#include "../cameracommands_fixture.h"

namespace worldselect {
struct Commands : Snapshot {
    using Snapshot::Snapshot;
    U raw[4][0x1100/4]{},cameras[4]{};
    U registry=0;
    void Install() {
        registry=Call(0x9c12a0);
        for (U j=0;j<4;++j) {
            U c=cameras[j]=P(raw[j]);
            Word(c)=0x1393e24;
            Word(c+4)=Word(c+8)=c+4;
            std::strcpy(reinterpret_cast<char*>(c+0x5cc),names[j]);
            Word(c+0x5dc)=U(std::strlen(names[j]));
            Word(c+0x5e0)=15;
            Word(c+0xb70)=floats::Bits(38.f+j*4);
            Word(c+0x5e8+0x10)=floats::Bits(50.f+j);
            Word(c+0xc24)=Word(c+0xc2c)=c+0x110;
            Word(c+0x110)=Word(c+0x114)=c+0x110;
        }
        Word(registry+4)=P(cameras);
        Word(registry+8)=Word(registry+12)=P(cameras+4);
        Inspect();
    }
    ~Commands() {
        if (registry) Word(registry+4)=Word(registry+8)=Word(registry+12)=0;
        for (auto& camera:raw) Call(0x9c6140,{0,0,0,0,0,P(camera)+0xc20});
    }
    void Remove(U index) {
        Call(0x9c1150,{},{registry,P(raw[index])});
        Inspect();
    }
    U Index(U c) const {
        for (U i=0;i<4;++i) if (c==P(raw[i])) return i;
        return ~0u;
    }
    void Inspect() {
        for (U f:{0x9c1480,0x9c13c0}) {
            U out[4]{};
            Call(f,{},{P(out)});
            const U stride=f==0x9c13c0 ? 0x568 : 4;
            Show((out[2]-out[1])/stride);
            for (U p=out[1];p<out[2];p+=stride) {
                if (stride==4) Show(Index(Word(p)));
                else {
                    Show(Word(p+0x10));
                    Call(0x8733d0,{0,0,0,0,0,p});
                }
            }
            if (out[1]) Call(0xbbc8a0,{},{out[1]});
        }
        for (auto name:names) Show(Index(Call(0x9c13a0,{},{P(name)})));
    }
    void Command(const char* command,bool active=true) {
        Word(0x18ca654)=P(ui.wrapper);
        Word(0x18ca63c)=active?view.Address():0;
        console32::ExecuteCommand(command);
        Word(0x18ca63c)=view.Address();
        Word(0x18ca654)=0;
        for (auto& camera:raw) {
            U c=P(camera),subject=Call(0x9bb250,{0,c});
            Show(Word(c+0xbb0));Show(Word(c+0xc28));
            Show(subject ? Word(subject+0x1a8) : ~0u);
            Show(Word(c+0xb74));Show(Word(c+0xbb4));Show(Word(c+0xbbc));
        }
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::snapshotUnits,[](auto rules,unsigned n) {
        console32::PrepareOutput();
        Call(0x417a30);Call(0x420030);
        console32::Handler handler(0,[](uint32_t,const char* text){worldselect::Message(text);});
        handler.Add();
        Call(0x108a6d0);
        for (const char* name:{"UI_TrackUnit"}) {
            auto* command=console32::FindCommand(name);
            worldselect::VerifyInput(command!=nullptr);
            worldselect::Message(command->name);
            worldselect::Message(command->help);
        }
        worldselect::CameraCommands<worldselect::Commands>(rules,n);
        Call(0x10bc220);
        handler.Remove();
        console32::FinishCommands();
    });
}
