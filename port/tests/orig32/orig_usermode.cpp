#include "rule_entities.h"
#include "user_selection.h"
#include "taskcounts.h"
#include "../usermode_fixture.h"

namespace usermode {
using bvser32::Word;
// Host exceptions cannot unwind across the saved image. Its three catch
// bodies take no arguments and return the address of their continuation.
void CheckCatch(U info,U handler,U continuation) {
    U block=Word(info+16),entry=Word(block+16);
    Verify(Word(info)==0x19930522 && Word(info+12)==1 && Word(block+12)==1);
    Verify(Word(entry)==9 && Word(entry+4)==0x151cc68 && Word(entry+12)==handler);
    Verify(Call(handler)==continuation);
}
struct Original {
    script32::State ui,otherVm;
    orders32::Unit units[4];
    unitmap32::DB<4> map;
    U controller[16]{},view[0x600/4]{};
    U rules;
    explicit Original(U rules) : rules(rules) {
        controller[0x30/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(controller);
        Word(0x18ca63c)=P(view);
        view[0x60/4]=P(map.head);
        view[0x64/4]=4;
        Verify(!ui.Run(script) && !otherVm.Run(other));
        for (U j=0;j<4;++j) {
            auto& unit=units[j];
            unit.Init(UnitId(j));
            unit.data[0xc/4]=P(view);
            map.nodes[j].key=UnitId(j);
            map.nodes[j].value=unit.Address();
            orders32::Attach(ui,unit,names[j]);
        }
        float position[3]={11.25f,2,38};
        std::memcpy(units[1].data+0x80/4,position,12);
    }
    ~Original() {
        for (auto& u:units) orders32::Detach(u);
        Word(0x18ca5d0)=Word(0x18ca63c)=0;
    }
    std::string Test(const Plan& p) {
        cmd32::Command command(p.type);
        auto* fields=command.values;
        fields[4]=p.target;
        fields[5]=p.entity;
        std::memcpy(fields+6,p.position,12);
        if (p.blueprint) fields[0x50/4]=Call(0x5b6f60,{0,rules},{p.blueprint-1});
        if (p.payload) blueprint32::Get(P(p.payload==1?ui.wrapper:otherVm.wrapper),fields+0x80/4,"payload");
        U data[5]={units[0].Address(),units[1].Address(),units[2].Address(),units[3].Address(),units[0].Address()};
        U list[3]={P(data),P(data+p.unitCount),P(data+5)};
        Call(0xa3c9b0);
        Call(0xa3d350,{0,p.clear,P(&command)},{P(list)});
        orders32::Selection selected;
        for (U j=0;j<p.unitCount && j<4;++j) selected.Append(data[j]);
        U result[5]{};
        Verify(Call(0xa3d000,{},{P(result),selected.Address(),P(&command),p.clear})==P(result));
        blueprint32::Set(ui.Get(),result,"reply");
        blueprint32::Release(result);
        Verify(!ui.Run("result=result..'/'..tostring(reply)"));
        return blueprint32::Result(ui);
    }
};
} // namespace usermode

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    usermode::CheckCatch(0x144eec0,0xa3caf9,0xa3cae8);
    usermode::CheckCatch(0x14ad098,0xa3d31d,0xa3d323);
    usermode::CheckCatch(0x14ad020,0xa3d4cc,0xa3d4d2);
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
    {
        bind32::EntitiesSession catalog(usermode::records);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        usermode::Run<usermode::Original>(catalog.rules,argc>1?std::atoi(argv[1]):64);
    }
    Call(0x10a3aa0);Call(0x10a3a90);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
