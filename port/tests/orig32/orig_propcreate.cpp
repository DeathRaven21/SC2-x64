#include "fresh_spawn.h"
#include "../propcreate_fixture.h"

namespace propcreate {
static void Play(U sim,const Scene& d) {
    using armycreate::Show;
    U db=Word(sim+0x9cc),grid=Word(sim+0x928)+0x50138;
    Show(taskcounts32::Count(0x807da0));
    Verify(U(taskcounts32::Count(0x807da0))==d.Expected());
    for (U i=0;i<d.Expected();++i) {
        auto p=Call(0x76ce10,{0,0,0,0,db},{0x2ff00000+i});
        Verify(p && Word(p)==0x137bf74 && !Word(p+0x1a8));
        Show(Word(p+0x190));Show(Word(p+0x19c)&255);
        Show((Word(p+0x2e4)>>8)&255);Show((Word(p+0x2e4)>>16)&255);Show(bool(Word(p+0x2e8)));
        Show(Word(p+0x14c));Show(Word(p+0x148));Show(Word(p+0x188)&255);
        for (U off:{0x7c,0x80,0x84,0x8c,0x2cc,0x2d0,0x2d4}) Show(Word(p+off));
        for (U off=0x98;off<0xd0;off+=4) Show(Word(p+off));
        Mask(reinterpret_cast<U*>(Word(grid)),Word(grid+16),d.props[i?i+1:0]);
    }
    U blueprint=0;
    for (U j=0;j<Scene::slots;++j) {
        const auto& item=d.props[j];
        // The cell helper reads signed shorts at +0 and +4. Vary the
        // intervening word while the map supplies terrain and water height.
        std::int16_t cell[]{std::int16_t(item.pose[4]),std::int16_t(-42-int(j)),
                           std::int16_t(20+8*j)};
        U p=j==3?Call(0x8089c0,{P(cell),0,0,0,0,sim},{blueprint})
                :Call(0x808a90,{0,P(item.name),sim},{P(cell)});
        Verify(bool(p)==(j!=1));
        if (!p) continue;
        blueprint=Word(p+0x194);
        Verify(blueprint && !Word(p+0x1a8));
        Call(0x809510,{p,0,0,0,0,0,mapcosts::Bits(item.scale)});
        for (U off:{0x190,0x14c,0x7c,0x2d4}) Show(Word(p+off));
        Show(Word(p+0x19c)&255);
        for (U off=0x98;off<0xb4;off+=4) Show(Word(p+off));
    }
}
static void Drain(U sim,const Request& request) {
    // Run the normal database release pass on records retired at shutdown.
    Call(0x76ce40,{},{Word(sim+0x9cc)});
    auto grid=Word(sim+0x928)+0x50138;
    for (auto& p:static_cast<const Scene&>(request).props)
        Mask(reinterpret_cast<U*>(Word(grid)),Word(grid+16),p);
    armycreate::Show(taskcounts32::Count(0x807da0));
}
static void Test(const Scene& d) {
    HookJump(0xefdd2e,reinterpret_cast<void*>(runtime32::TypeName));
    bind32::EntitiesSession catalog(d.records.c_str());
    catalog.Publish();
    std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
    World w{Sample(0)};
    U data[Scene::slots][16]{},props[]{0,P(data),P(data+Scene::slots),P(data+Scene::slots)};
    for (U i=0;i<Scene::slots;++i) {
        auto& p=d.props[i];
        stats32::Init(*reinterpret_cast<stats32::Text*>(data[i]),p.name);
        std::memcpy(data[i]+7,p.pose,28);
        data[i][14]=mapcosts::Bits(p.scale);
        data[i][15]=p.flag;
    }
    // The renderer translates BDF prop records into this launch vector.
    // mapprops independently compares that translation against 0xa86620.
    if (d.source==Scene::Empty) props[2]=props[1];
    RunGame(w,d,catalog.rules,P(reinterpret_cast<void*>(FileInfo)),true,
            [&](U sim,const Request&){ Play(sim,d); },d.source>=Scene::SkipMap ? 0:P(props),Drain);
    for (auto& entry:data) Call(0x4034a0,{0,P(entry)});
    Verify(!taskcounts32::Count(0x807da0));
}
} // namespace propcreate

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace propcreate;
    Prepare();
    int n=argc>1 ? std::atoi(argv[1]):16;
    for (int i=0;i<n;++i) Test(Scene(i));
    FinishSpawn();
}
