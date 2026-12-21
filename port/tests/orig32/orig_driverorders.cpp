#include "driver_orders.h"
#include "script_state.h"
#include "spatial_entities.h"
#include "unit_command.h"
#include "../driverorders_fixture.h"

namespace driverorders {
struct Original {
    clients::Host local{1,1,false};
    U table[1]{P(reinterpret_cast<void*>(Receive))};
    U sink[3]{P(table),P(sink+1),P(sink+1)};
    U send[2]{};
    local32::Driver driver{P(send),901};
    script32::State source;
    static int __stdcall Signal(U event) { Check(event==901);++signals;return 1; }
    static void __thiscall Receive(U,U message,U) { clients::Message(message); }
    Original() {
        SetImport(0x10c55b4,reinterpret_cast<void*>(Signal));
        Call(0x5ddf70,{0,local.m},{P("local"),0,42,0});
        Call(0x7f0970,{P(send),local.m});
        Call(0x4a4330,{local.m+4},{0,31,P(sink)});
    }
    ~Original() { Call(0x4a44c0,{},{P(sink)}); }
    void Submit(const Sample& x) {
        clients::ticks=x.now;
        driver.Set(x.beat,x.epoch,x.pending);
        Check(!source.Run(x.script));
        U army[8]{1,0,0},data=P(army+3);
        Call(0x46f8c0,{},{source.Get(),P("v")});
        Call(0x46f450,{0,data},{P(source.wrapper),U(-1)});
        Call(0x426690,{},{source.Get(),1});
        U ids[10]{},node[3]{};
        Call(0x402ec0,{0,P(ids+2)});
        Call(0x404650,{0,0,0,0,x.unit,P(node)},{P(ids+2)});
        if (x.immediate) Call(0x404650,{0,0,0,0,x.unit+5,P(node)},{P(ids+2)});
        U blueprint[7]{};
        blueprint[6]=15;
        Call(0x405770,{0,P(blueprint)},{P(x.name),U(std::strlen(x.name))});
        float where[2]{x.pose[4],x.pose[6]};
        U heading;
        std::memcpy(&heading,x.pose+5,4);
        cmd32::Command order(2);
        order.values[0]=x.id;
        order.values[4]=2;
        std::memcpy(order.values+6,x.pose+4,12);
        U research[]{x.id,~0u,2,3,1};
        U begin=P(x.cells),end=begin+4*x.count;
        U cells[]{begin,end,end,begin};
        U self=driver.Address(),result=~0u,reply=0;
        switch (x.kind) {
        case 0: reply=Call(0x86a690,{0,self},{P(&result)});break;
        case 1: reply=Call(0x86a760,{0,self},{P(&result)});break;
        case 2: reply=Call(0x86a830,{0,self},{P(&result)});break;
        case 3: reply=Call(0x86a900,{0,self},{P(&result)});break;
        case 4: reply=Call(0x86a9d0,{0,self},{P(&result)});break;
        case 5: reply=Call(0x86aaa0,{0,self},{P(&result),x.clear});break;
        case 6: reply=Call(0x86ab70,{0,self},{P(&result)});break;
        case 7: reply=Call(0x86ac40,{0,self},{P(&result),0,P(blueprint),P(where),heading});break;
        case 8: reply=Call(0x86ad20,{0,self},{P(&result),P(x.name),P(x.pose+4)});break;
        case 9: reply=Call(0x86adf0,{0,self},{P(&result),x.unit});break;
        case 10: reply=Call(0x86aec0,{0,self},{P(&result),x.unit,P(x.pose)});break;
        case 11: reply=Call(0x86af90,{0,self},{P(&result),x.unit,P(x.name),P(x.value)});break;
        case 12: reply=Call(0x86b070,{0,self},{P(&result),P(ids),P(&order),x.clear,x.immediate});break;
        case 13: reply=Call(0x86b150,{0,self},{P(&result),P(ids),P(&order),x.clear});break;
        case 14: reply=Call(0x86b230,{0,self},{P(&result),P(ids),P(&order),x.clear});break;
        case 15: reply=Call(0x86b310,{0,self},{P(&result),P(research),x.clear});break;
        case 16: reply=Call(0x86b3e0,{0,self},{P(&result),P(army)});break;
        case 17: reply=Call(0x86b4b0,{0,self},{P(&result),x.id,x.amount});break;
        case 18: reply=Call(0x86b580,{0,self},{P(&result),x.id,x.amount});break;
        case 19: reply=Call(0x86b650,{0,self},{P(&result),x.id,P(order.values+4)});break;
        case 20: reply=Call(0x86b720,{0,self},{P(&result),x.id,2});break;
        case 21: reply=Call(0x86b7f0,{0,self},{P(&result),x.id,P(cells),P(x.pose+4)});break;
        case 22: reply=Call(0x86b8d0,{0,self},{P(&result),x.id,x.unit});break;
        case 23: reply=Call(0x86b9a0,{0,self},{P(&result),P(x.name),data});break;
        case 24: reply=Call(0x86ba70,{0,self},{P(&result),P(x.name),data,P(ids)});break;
        }
        Check(reply==P(&result) && !driver.memory[0x30/4]);
        Call(0x7f2190,{0,P(send)},{1});
        Call(0x5df390,{0,local.m},{x.index+1});
        Status(x,result,driver.Pending());
        Call(0x4034a0,{0,P(blueprint)});
        Call(0x402df0,{0,P(ids+2)});
        Call(0x7ef310,{P(army)});
        Check(!source.Top());
    }
};
} // namespace driverorders
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    spatial32::Prepare();
    clients::Init();
    return driverorders::Run<driverorders::Original>(argc,argv);
}
