#include "anim.h"
#include <fcntl.h>
#include <io.h>

namespace animtest {
using anim32::U;
using anim32::Raw;
using anim32::Pack;
using anim32::Slot;
using anim32::Lookup;
using anim32::Word;

struct Rules : rules32::Rules {
    Raw catalog[8]{};
    std::string found;
    static Raw* __thiscall Find(Rules* self,stats32::Text* text) {
        std::string key(text->c_str(),text->size);
        self->found+=key+";";
        if (key.empty() || key.back()=='3') return nullptr;
        Check(key.back()>='0' && key.back()<='7');
        return self->catalog+(key.back()-'0');
    }
    Rules() : rules32::Rules(0xa4) {
        vt[0xa4/4]=P(reinterpret_cast<void*>(Find));
        for (auto& raw:catalog) raw.Make(*this,"sample");
    }
    ~Rules() { for (auto& raw:catalog) Call(0x550220,{0,P(&raw)},{0}); }
    int Index(Raw* p) { return p ? int(p-catalog) : -1; }
};

struct Driver : anim32::Fixture {
    Rules rules;
    Raw raw{};
    Pack pack{};
    void Metadata() {
        anim32::Enum(Lookup(0x1535a58),0x54f110);
        anim32::Enum(Lookup(0x1535a84),0x54f380);
        anim32::Enum(Lookup(0x1535aac),0x54f590);
        anim32::Metadata(Lookup(0x1535ad8),0x4c,0x54f8a0);
        anim32::Metadata(Lookup(0x1535b04),0x60,0x54fa90);
        anim32::Metadata(Lookup(0x1535b2c),0x44,0x54fcf0);
        anim32::Metadata(Lookup(0x1535b54),0xc8,0x550440);
        anim32::Metadata(Lookup(0x1535b7c),0x24,0x5508a0);
        anim32::Metadata(Lookup(0x1535ba0),0x74,0x550cf0);
        anim32::Fields(Lookup(0x1535b2c),0x54fd30,1);
        anim32::Fields(Lookup(0x1535b7c),0x5508e0,2);
        anim32::Fields(Lookup(0x1535ba0),0x550d30,1);
        Check(Call(0x54ef80)==Lookup(0x1535b54) && Call(0x54efe0)==Lookup(0x1535ba0));
        const U ids[]={0x1535a58,0x1535aac,0x1535a84,0x1535ad8,0x1535bc8,0x1535c30};
        const U cached[]={0x554430,0x554450,0x554470,0x554490,0x5544b0,0x554510};
        for (U i=0;i<6;++i) Check(Call(cached[i])==Lookup(ids[i]));
        anim32::Event event{};
        Check(Call(0x54f960,{P(&event.first)})==P(&event.first));
        Check(event.i1==-1 && event.i2==-1 && !event.v[0] && !event.v[1] && !event.v[2]);
        Call(0x54fb80,{0,0,0,0,P(&event.first)});
        Check(Call(0x54fb30,{P(&event)})==P(&event));
        Check(event.time==-1 && event.trigger==-1 && event.command==-1 && !event.direction && !event.owner);
        Call(0x54fbd0,{P(&event)});
        Check(event.time==-2);
        event.direction=1;
        Call(0x54fbd0,{P(&event)});
        Check(!event.time);
        Call(0x54fb80,{0,0,0,0,P(&event.first)});
        anim32::Entry entry{};
        Check(Call(0x550920,{P(&entry)})==P(&entry) && entry.weight==1 && !entry.raw);
        Call(0x4034a0,{0,P(&entry.name)});
    }
    void MakeRaw(const std::string& name) { raw.Make(rules,name); }
    void LoadRaw() { raw.bp.Load(vm); }
    void TraceRaw() {
        auto& list=raw.events;
        Check(list.owner==P(&raw));
        for (auto* e=list.all.begin;e!=list.all.end;++e) Check(e->owner==P(&list));
        for (auto& group:list.groups) {
            std::putchar('[');
            for (auto** p=group.begin;p!=group.end;++p) {
                Check(*p>=list.all.begin && *p<list.all.end);
                std::printf("%u,",unsigned(*p-list.all.begin));
            }
            std::putchar(']');
        }
        Print();
    }
    void DropRaw(bool alt) {
        if (alt) Call(0x5502f0,{0,0,0,0,0,P(&raw)});
        else Call(0x550220,{0,P(&raw)},{0});
    }
    void MakePack(const std::string& name) { pack.Make(rules,name); }
    void LoadPack() { rules.found.clear(); pack.bp.Load(vm); }
    void TracePack(U seed) {
        std::printf("%s %d",rules.found.c_str(),pack.total);
        U generator[625]{},sim[0x928/4]{};
        Call(0x411580,{seed,0,P(generator)});
        auto& global=Word(0x18ca52c);
        auto saved=global;
        global=0;
        for (int i=0;i<35;++i) {
            if (i==1) global=P(sim);
            if (i==2) sim[0x924/4]=P(generator);
            auto* value=reinterpret_cast<Raw*>(Call(0x550ab0,{0,0,0,0,P(&pack)}));
            std::printf(" %d",rules.Index(value));
        }
        global=saved;
        std::printf(" %u",generator[624]);
        for (U bound:{0u,1u,3u,0x80000000u,0xffffffffu})
            std::printf(" %08x",Call(0x54f040,{0,0,P(generator)},{bound}));
        Print();
    }
    void DropPack(bool alt) {
        if (alt) Call(0x550a70,{0,0,0,0,P(&pack)});
        else Call(0x550a10,{0,P(&pack)},{0});
    }
};
} // namespace animtest

int main(int argc,char** argv) {
    if (argc>1 && std::string(argv[1])=="--input") _setmode(_fileno(stdin),_O_BINARY);
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    anim32::Register();
    int rc=animtest::Exercise<animtest::Driver>(argc,argv);
    animtest::Check(!anim32::Word(Call(0x5488b0)+0x24));
    for (uint32_t fn:{0x109e180u,0x109e120u,0x109e060u,0x109dfa0u,0x109df40u,0x109dee0u,
                      0x109ded0u,0x109dec0u,0x109deb0u,0x10a1950u}) Call(fn);
    return rc;
}
