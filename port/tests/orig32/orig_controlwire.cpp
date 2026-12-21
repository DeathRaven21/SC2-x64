#include "script_state.h"
#include "bvser.h"
#include "spatial_entities.h"
#include "../controlwire_fixture.h"

namespace controlwire {
struct Original {
    struct Manager {
        U* vt;
        U slots[18]{};
        Wire wire;
        Manager() : vt(slots) { slots[17]=P(reinterpret_cast<void*>(&Emit)); }
        static void __thiscall Emit(Manager* self,U* msg) {
            self->wire.Capture(reinterpret_cast<const char*>(msg[0]),msg[1]-msg[0]);
        }
    } manager;
    script32::State source,destination;
    U send[2]{},decode[7]{};
    Original() {
        U record=0;
        Call(0x7f0970,{P(send),P(&manager)});
        Call(0x7ee400,{P(decode),0,P(&record)},{P(send),0,P(destination.wrapper)});
    }
    ~Original() { Call(0x7ee440,{},{P(decode)}); }
    void Send(const Sample& x) {
        auto* w=x.w;
        Check(!source.Run(x.script.c_str()));
        U cmd[8]{w[0],w[1],w[2]},data=P(cmd+3);
        Call(0x46f8c0,{},{source.Get(),P("v")});
        Call(0x46f450,{0,data},{P(source.wrapper),U(-1)});
        Call(0x426690,{},{source.Get(),1});
        U s=P(send),name=P(x.name.c_str());
        switch(x.type) {
        case 2:Call(0x7f0a60,{0,s});break;
        case 3:Call(0x7f0af0,{0,s},{P(w),w[4]});break;
        case 4:Call(0x7f0c00,{0,s});break;
        case 5:Call(0x7f0c90,{0,s});break;
        case 6:Call(0x7f0d20,{0,s});break;
        case 7:Call(0x7f0db0,{0,s});break;
        case 8:Call(0x7f0e40,{0,s},{x.bit});break;
        case 9:Call(0x7f0f00,{0,s});break;
        case 10: {
            U id[7]{};id[6]=15;
            Call(0x405770,{0,P(id)},{name,U(x.name.size())});
            Call(0x7f0f90,{0,s},{w[0],P(id),P(w+1),w[3]});
            Call(0x4034a0,{0,P(id)});break;
        }
        case 11:Call(0x7f10e0,{0,s},{name,P(w)});break;
        case 12:Call(0x7f11d0,{0,s},{w[0]});break;
        case 13:Call(0x7f1290,{0,s},{w[0],P(w+1)});break;
        case 14:Call(0x7f1390,{0,s},{w[0],name,P(x.value.c_str())});break;
        case 0x12:Call(0x7f1780,{0,s},{P(w),x.bit});break;
        case 0x13: {
            U copy[8]{};
            Call(0x7f0350,{0,0,0,0,P(cmd)},{P(copy)});
            Call(0x7f1860,{0,s},{P(copy)});
            Call(0x7ef310,{P(copy)});break;
        }
        case 0x1b:Call(0x7f2020,{0,s},{name,data});break;
        case 0x1c: {
            U ids[10]{},result[3]{};
            Call(0x402ec0,{0,P(ids+2)});
            for (U id:x.ids) Call(0x404650,{0,0,0,0,id,P(result)},{P(ids+2)});
            Call(0x7f20d0,{0,s},{name,data,P(ids)});
            Call(0x402df0,{0,P(ids+2)});break;
        }
        }
        Call(0x7ef310,{P(cmd)});
        auto packet=manager.wire.Input(x);
        U message[20]{P(packet.data()),P(packet.data()+packet.size())};
        Call(0x7ee4f0,{0,P(decode)},{P(message)});
        Check(!source.Top() && !destination.Top());
    }
};
} // namespace controlwire
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();spatial32::Prepare();
    return controlwire::Run<controlwire::Original>(argc,argv);
}
