#include "console.h"
#include "script_state.h"
#include "../userspawn_fixture.h"

namespace userspawn {
static U& W(U p) { return *reinterpret_cast<U*>(p); }
struct Original {
    U view[0x550/4]{},controller[16]{},inner[14]{},wrapper[2]{};
    U slots[21]{},client=P(slots),send[2]{},driver[0x1f0/4]{0x13808a4};
    U first=9,second=4,armies[3]{P(&first),0,P(&second)};
    U ruleSlots[16]{},rules=P(ruleSlots),sound[9]{};
    U cameraSlots[8]{},camera=P(cameraSlots),cameraSlot=P(&camera),cameras=0;
    std::uint16_t samples[(width+1)*(height+1)]{};
    U field[3]{P(samples),width+1,height+1};
    U terrain[0x1540/4]{P(field),0,0,0,width,height};
    static inline U unit[0x100/4]{};
    script32::State vm;
    console32::Handler handler{0,[](U,const char* line){Message(line);}};
    static void __thiscall Broadcast(U,U* msg) {
        Packet(reinterpret_cast<const char*>(msg[0]),msg[1]-msg[0]);
    }
    static const char* __thiscall Name(U) { return "WorldCamera"; }
    static float* __thiscall Project(U,float* out,const float* p,U plane) {
        Check(plane==1);
        Pick(out,p[0],p[1]);
        return out;
    }
    static U __thiscall FindUnit(U,U* id) {
        return Lookup(reinterpret_cast<const char*>(id[6]<16?P(id+1):id[1])) ? P(unit) : 0;
    }
    static void __thiscall Feedback(U) { std::printf(" !"); }
    Original() {
        Check(!vm.Run(setup));
        W(0x18ca654)=controller[12]=view[0x28/4]=P(vm.wrapper);
        W(0x18ca5d0)=P(controller);
        slots[17]=P(reinterpret_cast<void*>(Broadcast));
        Call(0x7f0970,{P(send),P(&client)});
        driver[0x28/4]=P(send);
        driver[0x60/4]=1;
        W(0x18f0698)=P(driver);
        Call(0x411580,{123^456,0,0x18cb2e8});
        Fill(samples);
        wrapper[1]=P(terrain);
        inner[13]=P(wrapper);
        view[13]=P(inner);
        view[0x408/4]=P(armies);
        view[0x40c/4]=P(armies+3);
        ruleSlots[15]=P(reinterpret_cast<void*>(FindUnit));
        view[0x30/4]=P(&rules);
        std::strcpy(reinterpret_cast<char*>(unit+3),"TestName");
        unit[7]=8;
        unit[8]=15;
        sound[8]=P(reinterpret_cast<void*>(Feedback));
        W(0x18f0c20)=P(sound);
        cameraSlots[1]=P(reinterpret_cast<void*>(Name));
        cameraSlots[7]=P(reinterpret_cast<void*>(Project));
        cameras=Call(0x9c12a0);
        W(cameras+4)=P(&cameraSlot);
        W(cameras+8)=W(cameras+12)=P(&cameraSlot+1);
        for (U f:{0x108a3d0,0x108a410,0x108a450}) Call(f);
        for (auto* name:names) {
            auto* c=console32::FindCommand(name);
            Check(c);
            std::printf("%s %s\n",c->name,c->help);
        }
        handler.Add();
    }
    ~Original() {
        handler.Remove();
        for (U f:{0x10bc040,0x10bc010,0x10bbfe0}) Call(f);
        for (auto* name:names) Check(!console32::FindCommand(name));
        W(0x18ca63c)=W(0x18ca5d0)=W(0x18ca654)=W(0x18f0698)=W(0x18f0c20)=0;
        W(cameras+4)=W(cameras+8)=W(cameras+12)=0;
    }
    void Begin(bool active,U army,bool water,int sx,int sz,float x,float y,float z) {
        W(0x18ca63c)=active?P(view):0;
        view[0x4c0/4]=army;
        terrain[0x1534/4]=water;
        terrain[0x1538/4]=0x41000000;
        unit[0xdc/4]=sx+(sz<<8)+0x10000;
        float p[]{x,y,z};
        std::memcpy(view+0x510/4,p,12);
    }
    void Execute(const char* cmd) {
        console32::ExecuteCommand(cmd);
        Check(vm.Top()==0);
    }
    U Next() { return Call(0x537600); }
};
} // namespace userspawn
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    int result=userspawn::Run<userspawn::Original>(argc>1?std::atoi(argv[1]):512);
    console32::FinishCommands();
    return result;
}
