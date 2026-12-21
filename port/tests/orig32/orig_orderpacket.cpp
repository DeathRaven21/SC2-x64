#include "unit_command.h"
#include "../orderpacket_fixture.h"

namespace orders {
struct Blueprint {
    U prefix[2]{},id[7]{};
    explicit Blueprint(const char* name) {
        id[6]=15;
        Call(0x405770,{0,P(id)},{P(name),U(std::strlen(name))});
    }
    ~Blueprint() { Call(0x4034a0,{0,P(id)}); }
};
struct Manager {
    U* vt;
    U slots[18]{};
    Wire wire;
    Manager() : vt(slots) { slots[17]=P(reinterpret_cast<void*>(&Send)); }
    static void __thiscall Send(Manager* self,U* msg) {
        self->wire.Capture(reinterpret_cast<const char*>(msg[0]),msg[1]-msg[0]);
    }
};
struct Rules {
    U* vt;
    U slots[15]{};
    Blueprint found{"canonical"};
    Rules() : vt(slots) { slots[14]=P(reinterpret_cast<void*>(&Find)); }
    static U __thiscall Find(Rules* self,U* id) {
        auto* name=reinterpret_cast<const char*>(id[6]<16?P(id+1):id[1]);
        Output(name);
        return std::strcmp(name,"missing")?P(&self->found):0;
    }
};
struct Original {
    Manager manager;
    Rules rules;
    script32::State source,destination;
    U send[2]{},decode[7]{};
    Original() {
        U replay=0;
        Call(0x7f0970,{P(send),P(&manager)});
        Call(0x7ee400,{P(decode),0,P(&replay)},{P(send),P(&rules),P(destination.wrapper)});
    }
    ~Original() {
        Call(0x7ee440,{},{P(decode)});
    }
    void Run(const Trial& t) {
        cmd32::Command cmd(t.words[3]);
        U* x=cmd.values;
        std::memcpy(x,t.words,20*4);
        std::memcpy(x+28,t.words+28,16);
        Blueprint bp(t.blueprint.c_str());
        x[20]=t.blueprint.empty()?0:P(&bp);
        U zero=0;
        Call(0x6039c0,{0,0,0,0,P(x+22)},{U(t.cells.size()),P(&zero)});
        if (!t.cells.empty()) std::memcpy(reinterpret_cast<void*>(x[22]),t.cells.data(),4*t.cells.size());
        Check(!source.Run(t.lua.c_str()));
        Call(0x46f8c0,{},{source.Get(),P("v")});
        Call(0x46f450,{0,P(x+32)},{P(source.wrapper),U(-1)});
        Call(0x426690,{},{source.Get(),1});
        U ids[10]{},output[3]{};
        Call(0x402ec0,{0,P(ids+2)});
        for (U id:t.ids) Call(0x404650,{0,0,0,0,id,P(output)},{P(ids+2)});
        if (!t.kind) Call(0x7f1480,{0,P(send)},{P(ids),P(x),t.clear,t.immediate});
        else Call(t.kind==1?0x7f15a0:0x7f1690,{0,P(send)},{P(ids),P(x),t.clear});
        Call(0x402df0,{0,P(ids+2)});
        auto bytes=manager.wire.bytes;
        U message[20]{P(bytes.data()),P(bytes.data()+bytes.size())};
        Call(0x7ee4f0,{0,P(decode)},{P(message)});
        Check(!source.Top() && !destination.Top());
    }
};
} // namespace orders
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return orders::Cases<orders::Original>(argc>1?std::atoi(argv[1]):1024);
}
