#include "simretrieve_original.h"
#include "../simlaunch_fixture.h"

namespace launch {
struct Sortie : RunFlight {
    using RunFlight::RunFlight;
    alignas(8) U commands[0xcd0/4]{};
    U manager=P(commands),launch=0,army[0x350/4]{P(armyVT)};
    cmdqueue32::Queue prepared{u};
    static void __thiscall Wake(U) {}
    U dispatchVT[2]{0,P(reinterpret_cast<void*>(Wake))},dispatch=P(dispatchVT);
    void Launch(Selection selection,Cell goal) {
        if (selection==All) {
            U blank[0x80/4]{};
            std::memset(blank+0x30/4,0xcc,0x50);
            Check(Call(0x6d1bb0,{0,0,0,0,P(blank)})==P(blank));
            for (U j=0x30;j<0x54;j+=4) Check(!Word(P(blank)+j));
            Check(!Byte(P(blank)+0x54) && blank[0x60/4]==blank[0x64/4]);
            Call(0x6d3e00,{},{P(blank)});
        }
        Word(s+0x9d0)=manager;
        Call(0xb7f3f0,{s+0x58});
        Check(Call(0x7eb8f0,{},{manager,s})==manager);
        Word(u+0x75c)=P(&prepared);Word(u+0x84c)=P(&dispatch);
        Word(u+0x1b0)=P(army);
        auto& parent=drive.command[1];
        parent.result=0;
        drive.Schedule(P(&parent),P(drive.commandVT),0x980);
        Word(c+0x110)=v+8;Word(c+0x104)=c+0x114;
        if (selection==Selected) {
            Word(c+0x110)=u+8;Word(c+0x114)=v+8;Word(c+0x104)=c+0x118;
        }
        if (selection==Foreign) {
            unit32::SetupEntity(guest+8,true);
            Word(guest+0x77c)=u+4;
            Word(c+0x114)=guest+8;Word(c+0x104)=c+0x118;
        }
        if (selection==NoGuard) Word(u+0x738)=0;
        match.transportation=selection==Reposition || selection==Stationary;
        if (selection==Stationary) Word(v+0x758)=0;
        Word(c+0x98)=selection==All?26:27;
        Word(c+0x128)=0;Word(c+0x124)=2;
        Word(c+0x130)=Bits(goal.x+.5f);Word(c+0x138)=Bits(goal.z+.5f);
        launch=Call(0x6d3f30,{},{P(&parent),v,c});
        Check(launch && Word(launch)==0x1369670 && (Word(v+0x318)&0x200));
    }
    void ObserveLaunch() {
        Show(Word(launch+0x24));Show(Byte(launch+0x54));Show((Word(launch+0x64)-Word(launch+0x60))/4);
        Show(Word(launch+0x50));Show(Word(p+0x28));Show((Word(p+0x6c)-Word(p+0x68))/4);
        TraceFlight();
    }
    U guardTask=0;
    void StartGuard() {
        auto cmd=prepared.values.At(0);
        Check(cmd && Word(cmd+0x98)==17);
        Word(u+0x738)=8;
        auto& parent=drive.command[0];
        parent.result=0;
        drive.Schedule(P(&parent),P(drive.commandVT),0x980);
        guardTask=Call(0x6d3f30,{},{P(&parent),u,cmd});
        Check(guardTask && Word(guardTask)==0x1369bec && (Word(u+0x318)&0x10));
    }
    void ObserveGuard() {
        Show(Word(guardTask+0x24));Show(Byte(guardTask+0x70));
        for (U j=0x80;j<=0x8c;j+=4) Show(Word(guardTask+j));
        auto nav=Word(u+0x858);
        Show(Call(Word(Word(nav)+0x2c),{0,nav})&255);
    }
    void StopGuard() {
        auto thread=drive.command[0].thread;
        Check(thread && Word(thread+0x10)==guardTask && (Call(0x4087a0,{thread})&255));
        Check(!(Word(u+0x318)&0x10));
        guardTask=0;
    }
    void EndLaunch(Selection selection) {
        Check(!(Word(v+0x318)&0x200));
        Check(Loaded()==(selection==Foreign));
        Show(Loaded());Show(Word(p+0x2c));Show(prepared.values.Size());
        auto cmd=prepared.values.Size()?prepared.values.At(0):0;
        Check(bool(cmd)==(selection!=Foreign && selection!=NoGuard));
        if (cmd) {
            for (U off=0x40;off<=0x58;off+=4) Show(Word(cmd+off));
            for (U off:{0x98,0x9c,0xa4,0xa8,0xac}) Show(Word(cmd+off));
            Check(Word(cmd+0x98)==17);
            Call(0x7fafc0,{},{P(&prepared)});
            Call(0x7f3070,{0,cmd},{1});
        }
        Check(!Word(manager+12));
        Call(0x7eb9a0,{},{manager});
        Word(u+0x75c)=P(queue[0]);Word(u+0x84c)=0;
    }
};
} // namespace launch

int main(int argc,char** argv) {
    return TestRefuel<launch::Sortie>(argc,argv,launch::Run<launch::Sortie>);
}
