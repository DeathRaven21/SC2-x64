#include "world_view.h"
#include "../rangeextract_fixture.h"

namespace worldselect {
struct RangeHost : Original {
    using Original::Original;
    static inline U config[12]{};
    static inline bool shifted=false;
    static U __thiscall Configuration(void*) { return P(config); }
    static U __stdcall Foreground() { return 42; }
    static short __stdcall KeyState(int) { return shifted?-1:0; }

    void Extract(const Ranges& r) {
        U actor=units[0].Address(),bp=Word(actor+0x1ac);
        Word(bp+0x260)=WordOf(r.guard);
        Word(bp+0x274)=WordOf(r.staging);
        Word(bp+0x41c)=WordOf(r.shield);
        U i=0;
        for (U off:{0x6f4,0x6ec,0x6f0,0x704,0x714,0x720}) Word(bp+off)=r.Sensor(i++);
        Word(bp+0x700)=(U(r.stealth)<<8)|(U(r.cloak)<<16);
        for (i=0;i<8;++i) Word(actor+0x130+i*4)=r.Sensor(i+6);
        Word(actor+0x244)=r.flags;
        Word(actor+0x66c)=r.caps;
        Word(actor+0x65c)=WordOf(float(r.trial%13));
        Word(actor+0x660)=WordOf(float(r.trial%19));
        U ids[]={13,55,14};
        Word(actor+0xb8)=P(ids);
        Word(actor+0xbc)=P(ids+3);
        Word(units[2].Address()+0x15c)|=r.trial%7==0;
        Word(actor+0xa8)=WordOf(r.rate);
        Word(actor+0x1a0)=WordOf(-1);
        std::memcpy(reinterpret_cast<void*>(actor+0x8c+16),r.p,12);
        std::memcpy(reinterpret_cast<void*>(actor+0x70+16),r.next,12);
        Word(actor+0x70)=Word(actor+0x8c)=WordOf(1);

        U saved[3][3]{},weapons[3][10][0x134/4]{},info[3][10][0x130/4]{},list[3][10]{};
        for (U a=0;a<3;++a) {
            auto& data=units[a].data;
            data[0x3a8/4]=P(info[a]);
            data[0x3ac/4]=P(info[a]+r.Count(a));
            U b=data[0x1ac/4]+0x8e4;
            std::memcpy(saved[a],reinterpret_cast<void*>(b),12);
            Word(b)=P(list[a]);
            Word(b+4)=Word(b+8)=P(list[a]+r.Count(a));
            for (U j=0;j<r.Count(a);++j) {
                auto w=r.Level(a,j);
                auto* item=weapons[a][j];
                list[a][j]=P(item);
                item[0x80/4]=w.kind;
                item[0x128/4]=U(w.dummy)<<24;
                item[0x12c/4]=U(w.disabled)<<8;
                item[0xbc/4]=WordOf(w.effective);
                item[0xdc/4]=WordOf(w.maximum);
                item[0xe4/4]=WordOf(w.minimum);
                info[a][j][0x120/4]=WordOf(w.lo);
                info[a][j][0x124/4]=WordOf(w.hi);
                info[a][j][0x12c/4]=w.active;
            }
        }

        script32::State ui;
        U owner[16]{};
        owner[0x30/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(owner);
        Verify(!ui.Run(CommandMode(r.trial).c_str()));
        U methods[3]{},app=P(methods),window[0x98/4]{0,42,43};
        U old=Word(0x18f3238);
        Word(0x18f3238)=P(&app);
        methods[2]=P(reinterpret_cast<void*>(Configuration));
        config[10]=P(window); config[11]=P(window)+sizeof window;
        shifted=r.shifted;
        auto run=[&](U table,U kind=0) {
            U x[]={table,kind},v[]={WordOf(1),WordOf(2),WordOf(3),WordOf(4)};
            auto report=[&](U flag) {
                Show(flag&255); for (U word:v) Show(word);
            };
            report(Call(Word(table+4),{0,P(x)},{P(v),bp,P(r.p)}));
            report(Call(Word(table+8),{0,P(x)},{P(v),actor,WordOf(r.fraction)}));
            if (table<=0x1394f78) {
                U obj=Call(0xefe00e,{},{sizeof x});
                std::memcpy(reinterpret_cast<void*>(obj),x,sizeof x);
                Verify(Call(Word(table),{0,obj},{1})==obj);
            }
        };
        run(0x1394f58);
        for (i=1;i<=6;++i) run(0x1394f68,i);
        for (U v=0x1394f78;v<=0x1394ff8;v+=16) run(v);
        Verify(ui.Top()==0);
        Word(0x18f3238)=old;
        Word(0x18ca5d0)=0;
        for (U a=0;a<3;++a)
            std::memcpy(reinterpret_cast<void*>(units[a].data[0x1ac/4]+0x8e4),saved[a],12);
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
    Call(0x1088aa0);
    Call(0x108e540);
    Call(0x108e520);
    SetImport(0x10c58a0,reinterpret_cast<void*>(worldselect::RangeHost::Foreground));
    SetImport(0x10c589c,reinterpret_cast<void*>(worldselect::RangeHost::KeyState));
    Call(0x10671e0);
    {
        auto data=worldselect::RangeCatalog();
        bind32::EntitiesSession catalog(data.c_str());
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        worldselect::ExtractAll<worldselect::RangeHost>(catalog.rules,argc>1?std::atoi(argv[1]):512);
    }
    Call(0x10a3aa0);Call(0x10a3a90);
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
