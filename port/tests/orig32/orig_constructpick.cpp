#include "world_view.h"
#include "../selectionbar_fixture.h"

namespace worldselect {
static void Case(Data& grid,U rules,U n) {
    SelectionCase plan(n);
    orders32::Unit units[25];
    Original driver(grid,rules);
    Word(driver.view.Address()+0x4c0)=plan.focus;
    *reinterpret_cast<unsigned char*>(0x18ca540)=n%3!=1;
    for (U i=0;i<=plan.count;++i) {
        auto& entity=units[i];
        entity.Init(i+12);
        U ordinal=i==plan.count?(n/5)%10:plan.ordinal[i];
        U bp=Call(0x5b6f60,{0,rules},{ordinal});
        entity.data[0xc/4]=driver.view.Address();
        entity.data[0x180/4]=P(driver.view.army);
        entity.data[0x1ac/4]=bp;
        entity.data[0x5c0/4]=bp;
        if (i==plan.count) break;
        U pair[3]{};
        Call(0x9c5d70,{0,0,0,0,P(pair)},{driver.Selection(),entity.Address()});
    }
    auto unitId=[](U p) { return p?Word(p+0x1a8):0; };
    auto* cursor=units+plan.count;
    Word(driver.view.Address()+0x51c)=n%7?cursor->Address()+8:0;
    constexpr U panel=0x18f37f8;
    U result[3]{};
    Call(0xbd0220);
    if (Call(0xbd1250,{},{P(result)})!=P(result)) std::abort();
    U first=unitId(Call(0xbd1740,{},{panel}));
    U hover=unitId(Call(0xbd1210));
    U current=driver.Mask(panel+8),copy=driver.Mask(P(result));
    U single=Call(0xbd17d0,{},{1});
    U pointed=Call(0xbd17d0,{},{0});
    std::printf("%u %u %u %08x %08x %u %u ",n,hover,first,current,copy,single,pointed);
    Word(driver.view.Address()+0x51c)=0;
    std::printf("%u %u %u\n",unitId(Call(0xbd1740,{},{panel})),driver.Mask(panel+8),driver.Mask(P(result)));
    Call(0x9c2560,{P(result)});
    Call(0xbd0350);
    *reinterpret_cast<unsigned char*>(0x18ca540)=0;
}
} // namespace worldselect

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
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
        bind32::EntitiesSession catalog(worldselect::BarRecords().c_str());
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
