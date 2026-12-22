#include "world_view.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../userupgrades_fixture.h"

namespace worldselect {
struct UpgradeList {
    U data[3]{};
    U Address() { return P(data); }
    U Head() { return data[1]; }
    U Count() { return data[2]; }
    void Dump(Original& driver) {
        U end=Head(),it=0,sentinel=0;
        RequireUpgrade(Call(0xa47380,{P(&it),Address()})==P(&it));
        RequireUpgrade(Call(0xa47390,{P(&sentinel),Address()})==P(&sentinel) && sentinel==end);
        U second=0;
        RequireUpgrade(Call(0xa47bb0,{P(&second),it})==P(&second) && second==it);
        Show(Count());
        U n=0;
        while (Call(0xa473c0,{P(&it),0,P(&sentinel)})&255) {
            U value=Call(0xa473a0,{P(&it)});
            RequireUpgrade(Call(0xa47bc0,{P(&second)})==value);
            RequireUpgrade(value==it+8 && Word(Word(it)+4)==it);
            U index=0;
            while (index<4 && Word(driver.commands[index]+0xcc)!=Word(value)) ++index;
            RequireUpgrade(index<4 && n++<Count());
            Show(index);
            Call(0xa473b0,{P(&it)});
            Call(0xa47bd0,{P(&second)});
            RequireUpgrade(it==second);
        }
        RequireUpgrade(it==end && n==Count());
        RequireUpgrade(Call(0xa47be0,{P(&second),0,P(&sentinel)})&255);
        for (U k=0;k<n;++k) Call(0xabe830,{P(&it)});
        RequireUpgrade(it==Word(end));
    }
    void Release(U f) {
        Call(f,{Address()});
        RequireUpgrade(!data[1] && !data[2]);
    }
};

static void Case(Data& grid,U rules,U n) {
    CapPlan plan(n);
    Original driver(grid,rules);
    driver.Apply(plan.p);
    Show(n);
    for (U slot=0;slot<3;++slot) {
        for (U j=0;j<ExtraCount(n,slot);++j)
            driver.q[slot].Add(driver.commands[ExtraId(n,slot,j)],3,~0u);
        UpgradeList source,copy;
        RequireUpgrade(Call(0xab7c00,{},{driver.units[slot].Address(),source.Address()})==source.Address());
        driver.q[slot].Clear(4);
        source.Dump(driver);
        RequireUpgrade(Call(0xabdd70,{},{copy.Address(),source.Address()})==copy.Address());
        RequireUpgrade(source.Head()!=copy.Head());
        U entry=Word(driver.commands[(n+slot)%4]+0xcc);
        Call(0xabddf0,{P(&entry)},{copy.Address()});
        copy.Dump(driver);
        U first=Word(copy.Head()),next=Word(first),out=0;
        RequireUpgrade(Call(0xabe7f0,{0,0,0,0,copy.Address(),P(&out)},{first})==P(&out) && out==next);
        copy.Dump(driver);
        Call(0xa48150,{0,0,0,0,source.Address()});
        RequireUpgrade(!source.Count() && Word(source.Head())==source.Head() && Word(source.Head()+4)==source.Head());
        source.Release(0xa47360);
        copy.Release(0xa47b90);
    }
    std::putchar('\n');
}
static void Limits() {
    vector32::Cleanup(0xabdd70,{0xabddd6});
    vector32::Cleanup(0xabe740,{0xabe7a4});
    vector32::expectedMessage="list<T> too long";
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    U list[3]{0,0,0x3ffffffeu};
    Call(0xabe130,{0,P(list)});
    RequireUpgrade(list[2]==0x3fffffffu);
    Call(0xabe130,{0,P(list)});
    RequireUpgrade(vector32::captured);
}
} // namespace worldselect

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
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(true);
    Call(0xb661b0);
    clients::Init();
    {
        bind32::EntitiesSession catalog(worldselect::dispatchRecords);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Data grid;
        int n=argc>1?std::atoi(argv[1]):512;
        for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules,i);
    }
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
    worldselect::Limits();
}
