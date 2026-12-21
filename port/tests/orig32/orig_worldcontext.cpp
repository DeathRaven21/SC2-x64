#include "world_view.h"
#include <memory>
#include "../worldcontext_fixture.h"

namespace worldselect {
struct ContextQuery : Original {
    using Original::Original;
    void Probe(const Context& p) {
        script32::State ui;
        auto prefs=p.separate?std::make_unique<script32::State>():nullptr;
        U owner[16]{};
        owner[0x30/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(owner);
        Word(0x18ca654)=P(prefs?prefs->wrapper:ui.wrapper);
        view.data[0x28/4]=P(ui.wrapper);
        CheckContext(!ui.Run(script) && !ui.Run(p.init.c_str()));
        if (prefs) CheckContext(!prefs->Run(script) && !prefs->Run(p.init.c_str()));
        U other[3]{1,2,3};
        U armies[]{P(view.army),P(other),P(other+1),P(other+2)};
        view.data[0x408/4]=P(armies);
        if (p.relation) {
            U* bits=view.army+(p.relation==1?0xf8:0x118)/4;
            bits[2]=P(bits+6);bits[3]=bits[2]+4;bits[6]=1u<<p.owner;
        }
        if (p.observer) view.data[0x4c0/4]=~0u;
        formation[0x58/4]=p.spacing?0x3f000000:0;
        U cursor[9]{p.valid,0x41300000,0x40c00000,0x41000000};
        cursor[6]=p.hover;
        if (p.target<3) Call(0xab4ff0,{P(cursor+4),units[p.target].Address()});
        for (U i=0;i<3;++i) {
            auto& u=units[i].data;
            U bp=u[0x1ac/4];
            *reinterpret_cast<unsigned char*>(bp+0x2d6)=p.fly[i];
            Word(bp+0x7f8)=4;Word(bp+0x7fc)=p.slots;
            u[0x124/4]=p.layers[i];u[0x60/4]=p.flags[i];
            u[0x15c/4]|=p.building[i];
            u[0x290/4]=p.force[i]?0x100:0;

            *reinterpret_cast<unsigned char*>(bp+0x22c)=p.ignore;
            *reinterpret_cast<unsigned char*>(bp+0x694)=p.env;
            u[0x668/4]=i==2?p.targetMask:p.mask;
            u[0x674/4]=(p.capture?0x100:0)|(p.repair?0x10000:0);
            if (p.attached) u[0x290/4]|=0x10000;
            u[0x248/4]=p.state&64;u[0x24c/4]=p.state&~64u;
            u[0x64/4]=p.damage?0x41200000:0x42480000;u[0x68/4]=0x42480000;
            if (i==p.target) {
                u[0x1a8/4]|=(p.owner==4?255u:p.owner)<<20;
                u[0x180/4]=p.owner<4?armies[p.owner]:0;
            }
        }
        for (U addr:{0xa1e870,0xa20090}) {
            U event[24]{};
            CheckContext(Call(addr,{},{P(event),P(cursor),p.keys,view.Address()})==P(event));
            Show(event[0]);Show(event[1]);Show(event[2]?Word(event[2]+0x5c)+1:0);
            Show(event[21]);Show(event[22]);Show(event[23]);
            CheckContext(event[7]==cursor[4] && (event[3]&255)==p.valid);
            Call(0x9f1f60,{0,P(event)});
        }
        Call(0xab4ff0,{P(cursor+4),0});
        CheckContext(!ui.Top());
        std::printf("%s",blueprint32::Result(ui).c_str());
        if (prefs) {
            CheckContext(!prefs->Top());
            std::printf(" %s",blueprint32::Result(*prefs).c_str());
        }
        Word(0x18ca654)=Word(0x18ca5d0)=0;
    }
};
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
    Call(0x106b7b0);Call(0x106b7d0);
    Call(0x1066630);
    Call(0xb661b0);
    clients::Init();
    Call(0x10671e0);
    {
        // 0xac7200's typed exception handler resumes on the false return.
        auto block=bvser32::Word(0x14d7dac+16),eh=bvser32::Word(block+16);
        worldselect::CheckContext(bvser32::Word(eh+4)==0x151cc68 &&
            bvser32::Word(eh+12)==0xac7392 && Call(0xac7392)==0xac7398);
        auto data=worldselect::ContextCatalog();
        bind32::EntitiesSession catalog(data.c_str());
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::Contexts<worldselect::ContextQuery>(catalog.rules,argc>1?std::atoi(argv[1]):4096);
    }
    Call(0x10a3aa0);Call(0x10a3a90);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
