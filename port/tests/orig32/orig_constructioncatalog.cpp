#include "world_view.h"
#include "../constructioncatalog_fixture.h"

namespace worldselect {
static category32::Category& Category(U p) {
    return *reinterpret_cast<category32::Category*>(p);
}
static void SetCategory(U address,U rules,U mask) {
    auto& c=Category(address);
    c.Init();
    c.helper=rules;
    for (U i=0;i<8;++i) if ((mask>>i)&1) c.Add(i);
}
static void Case(Data& grid,U rules,U n) {
    CapPlan plan(n);
    Original driver(grid,rules);
    for (U i=0;i<3;++i) plan.p.units[i].category=(n+i)%8;
    driver.Apply(plan.p);
    U records[8]{};
    for (U i=0;i<8;++i) {
        U bp=records[i]=Call(0x5b6f60,{0,rules},{i});
        Word(bp+0x674)=Priority(n,i);
        if (i<4) {
            Category(bp+0x578).Reset();
            SetCategory(bp+0x578,rules,plan.build[i]);
        }
    }
    auto ordinal=[&](U bp) {
        for (U i=0;i<8;++i) if (bp==records[i]) return i;
        std::abort();
    };
    auto trace=[&](const U* v,U count) {
        for (U j=0;j<count;++j) std::printf("%u",ordinal(v[j]));
        std::putchar(' ');
    };
    U army=P(driver.view.army);
    SetCategory(army+0x1b8,rules,plan.army);
    std::printf("%u ",n);
    for (U i=0;i<3;++i) {
        U obj=driver.units[i].Address();
        Word(obj+0x180)=army;
        Word(obj+0x5c0)=plan.available[i] ? Word(obj+0x1ac) : 0;
        Word(obj+0x294)=((n+i)%17==5) ? 256 : 0;
        SetCategory(obj+0x5c8,rules,plan.blocked[i]);
        Word(driver.view.Address()+0x4c0)=(n/8)%2 ? ~0u : 0;
        std::printf("%u:",Call(0xbd9490,{0,obj})&255);
        U v[4]{};
        Call(0xbd68f0,{},{P(v),obj});
        trace(reinterpret_cast<U*>(v[1]),(v[2]-v[1])/4);
        Call(0x90c9b0,{0,0,0,0,P(v)});
        Category(obj+0x5c8).Reset();
    }
    Category(army+0x1b8).Reset();
    U entries[96]{},size=n%97;
    for (U i=0;i<size;++i) entries[i]=records[Sequence(n,i)];
    Call(0xbde750,{},{P(entries),P(entries+size),size,0});
    trace(entries,size);
    for (U i=0;i<8;++i) {
        Word(0x18f3870)=i;
        U mask=0;
        for (U j=0;j<8;++j)
            if (Call(0xbd4340,{0,0,0,0,records[j]})&255) mask|=1u<<j;
        std::printf("%02x ",mask);
    }
    std::puts("");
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
    Call(0x1066560);
    Call(0x108b260);
    {
        bind32::EntitiesSession catalog(worldselect::trayRecords);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Data grid;
        int n=argc>1?std::atoi(argv[1]):512;
        for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules,i);
    }
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
