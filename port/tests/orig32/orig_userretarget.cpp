#include "rule_entities.h"
#include "user_order.h"
#include "taskcounts.h"
#include "../userretarget_fixture.h"

namespace userretarget {
using bvser32::Word;
struct Original {
    struct Manager {
        U* vt;
        U slots[18]{};
        Manager() : vt(slots) { slots[17]=P(reinterpret_cast<void*>(&Emit)); }
        static void __thiscall Emit(Manager*,U* message) {
            Wire(reinterpret_cast<const char*>(message[0]),message[1]-message[0]);
        }
    } manager;
    U send[2]{};
    local32::Driver driver{P(send),1};
    usercmd32::Database db{0};
    orders32::Unit units[3];
    unitmap32::DB<3> map;
    orders32::View view{db,driver};
    U sim[0x940/4]{},region[4]{side|(side<<16),area},cost[4]{side|(side<<16),area};
    U pointers[2]{P(region),P(cost)},rs[2]{P(pointers),P(pointers)},cs[2]{P(pointers+1),P(pointers+1)};
    U catalog[5]{0,P(rs),P(rs+2),P(cs),P(cs+2)},owner=P(catalog);
    Original(Data& data,U rules) {
        Word(0x18ca52c)=P(sim);
        sim[0x92c/4]=P(&owner);
        region[3]=P(data.regions.data());
        cost[3]=P(data.costs.data());
        Call(0x7f0970,{P(send),P(&manager)});
        view.data[0x30/4]=rules;
        view.data[0x60/4]=P(map.head);
        view.data[0x64/4]=3;
        for (U i=0;i<3;++i) {
            units[i].Init(i+12);
            units[i].data[0xc/4]=view.Address();
            map.nodes[i].key=12+i;
            map.nodes[i].value=units[i].Address();
        }
        driver.Set(42,0,1);
    }
    ~Original() { Word(0x18ca52c)=0; }
    void Query(const Plan& p) {
        view.data[0x4c0/4]=p.observer?~0u:0;
        view.army[0x18c/4]=p.ignore;
        view.army[0x1ec/4]=p.limits;
        view.army[0x1f0/4]=0x41800000;
        auto bp=Call(0x5b6f60,{0,view.data[0x30/4]},{p.category});
        auto& dest=units[2];
        dest.data[0x1ac/4]=bp;
        std::memcpy(dest.data+0x80/4,p.position,12);
        U constant[15]{42,~0u,0x3f800000};
        constant[7]=bp;constant[14]=15;
        U cmd=db.Create(P(constant),true,1);
        Call(0xaa7360,{},{cmd,2,p.type});
        for (U j=0;j<p.members;++j) {
            auto& unit=units[j];
            float point[]={12,0,14};
            std::memcpy(unit.data+0x80/4,point,12);
            unit.data[0x288/4]=p.move;
            unit.data[0x28c/4]=j?5:p.path;
            Call(0xaa7030,{0,0,0,0,0,cmd},{2,unit.Address()});
        }
        U target[6]{},wire[5]{p.kind,p.known?14u:76u};
        std::memcpy(wire+2,p.position,12);
        U previous=dest.data[2];
        Verify(Call(0xab4dd0,{0,P(wire),0,0,P(target)})==P(target));
        Verify(target[0]==p.kind);
        if (p.kind==1 && p.known) {
            Verify(target[1]==dest.Address()+8 && target[2]==previous && dest.data[2]==P(target+1));
        } else Verify(!target[1] && !target[2] && dest.data[2]==previous);
        U bits[3]{};
        Verify(Call(0xab4ef0,{P(target),0,P(bits)})==P(bits));
        for (auto v:bits) Show(v);
        U entity=Call(0xab4fd0,{P(target)});
        Show(entity?Word(entity+0x1a8):~0u);
        Call(0xaa1a90,{},{cmd,P(target)});
        U result[6]{},out[5]{};
        Call(0xaa6780,{cmd},{P(result)});
        Call(0xab4e60,{P(out),P(result)});
        Show(out[0]);Show(out[1]);
        if (out[0]==2) {
            float x;
            std::memcpy(&x,out+2,4);
            Show(unsigned(x));
        }
        Call(0x659980,{0,P(result)});Call(0x659980,{0,P(target)});
    }
};
} // namespace userretarget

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
    Call(0xb661b0);
    clients::Init();
    Call(0x10671e0);
    {
        bind32::EntitiesSession catalog(userretarget::records);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        userretarget::Run<userretarget::Original>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    entitytest::Shutdown();
}
