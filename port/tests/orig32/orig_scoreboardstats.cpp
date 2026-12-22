#include "scoreboard_scene.h"

namespace scoreboard {
static U definitions[8][24]{},driver[21]{},manager[9]{},client[13]{};
static U driverOwner,managerOwner,clientOwner,last;
static U __thiscall Clients(U p) { Check(p==P(&driverOwner));return P(&managerOwner); }
static U __thiscall Find(U p,U id) {
    Check(p==P(&managerOwner));
    last=id;
    return trial.Online(id)?P(&clientOwner):0;
}
static U __thiscall Active(U p) { Check(p==P(&clientOwner));return trial.Connected(last); }
static float __thiscall Latency(U p) { Check(p==P(&clientOwner));return trial.Latency(last); }
static int __thiscall Speed(U p) { Check(p==P(&clientOwner));return trial.Speed(last); }
static U __thiscall Request(U p,U result) { Check(p==P(&driverOwner));Bet();Word(result)=1;return result; }
static U __thiscall Voice(U p,U id) { Check(p==0x18f0b38);return HasVoice(id); }
static U __thiscall MutedPlayer(U p,U id) { Check(p==0x18f0b38);return MutedState(id); }
static void __thiscall Mute(U p,U id,U value) { Check(p==0x18f0b38);SetMuted(id,bool(value&255)); }
struct CountersOriginal : Original {
    CountersOriginal() {
        HookJump(0xa9aad0,reinterpret_cast<void*>(Voice));
        HookJump(0xa9ab80,reinterpret_cast<void*>(MutedPlayer));
        HookJump(0xa9b0b0,reinterpret_cast<void*>(Mute));
        driverOwner=P(driver);
        managerOwner=P(manager);
        clientOwner=P(client);
        Word(0x18f0698)=P(&driverOwner);
        driver[3]=P(reinterpret_cast<void*>(Clients));
        driver[20]=P(reinterpret_cast<void*>(Request));
        manager[8]=P(reinterpret_cast<void*>(Find));
        client[1]=P(reinterpret_cast<void*>(Active));
        client[2]=P(reinterpret_cast<void*>(Latency));
        client[12]=P(reinterpret_cast<void*>(Speed));
    }
    void Configure() {
        for (U j=0;j<trial.Rows();++j) {
            Byte(refs[j]+0x1e0)=trial.Eliminated(j);
            U mic=Node(j*Stride+Mic);
            Word(mic+0x40)=Node(j*Stride+Group);
            Word(mic+0x48)=P(definitions[j]);
            definitions[j][23]=j;
        }
        U view=P(world);
        Word(view+0x4b8)=0;
        Byte(view+0x4a4)=trial.CanBet();
        Word(view+0x494)=trial.Request();
        Word(view+0x498)=trial.Source();
        Word(view+0x49c)=trial.Rounds();
        Word(view+0x4a0)=255;
        Byte(view+0x4c8)=trial.FreeFocus();
        Check(Call(0xc07630,{view})==unsigned(trial.CanBet() && !trial.FreeFocus()));
    }
    void Tick(float dt) { Call(0xc093a0,{},{Bits(dt)}); }
    void Speak(U id) { Check(speaker==0xc09b60);Call(speaker,{},{id}); }
    void Clock() {
        U n=Word(timers+8);
        std::printf(" tick%x.%u",Word(0x18f4c94),n);
        U h=Word(timers+4);
        Check(Byte(h+0x15) && n<=8);
        for (U j=0;j<trial.Rows();++j) {
            U ptr=Word(h+4);
            while (ptr!=h && Word(ptr+12)!=j)
                ptr=Word(ptr+(int(Word(ptr+12))<int(j)?8:0));
            if (ptr==h) continue;
            U field=Call(0xc0b1f0,{timers,0,0,0,0,P(&j)});
            Check(field==ptr+16);
            std::printf(" %u=%x",j,Word(field));
        }
    }
};
} // namespace scoreboard
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return scoreboard::Run<scoreboard::CountersOriginal,scoreboard::Counters>(argc,argv);
}
