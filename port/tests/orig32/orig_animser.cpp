#include "anim.h"
#include "../animser_fixture.h"
#include <vector>

namespace animtest {
using anim32::Word;
using anim32::Slot;
using anim32::Lookup;
using anim32::Raw;
using anim32::Pack;
using anim32::Events;
struct Driver {
    rules32::Rules rules{0xa4};
    U rawType=Lookup(0x1535b54),packType=Lookup(0x1535ba0),eventsType=Lookup(0x1535b2c);
    std::vector<Raw*> raws;
    std::vector<Pack*> packs;
    void Helpers() {
        rules.vt[0xa8/4]=rules.vt[0xa4/4];
        for (U a:{0x54ff90u,0x54ffe0u,0x5513e0u,0x550010u,0x550090u,0x5500c0u,0x551440u,0x5500f0u,
                  0x5504f0u,0x550540u,0x5514a0u,0x550570u,0x550600u,0x550630u,0x551500u,0x550660u,
                  0x550d50u,0x550da0u,0x551760u,0x550dd0u,0x550e60u,0x550e90u,0x5517c0u,0x550ec0u}) Call(a);
        Check(Word(eventsType+0x10)==0x54ffc0 && Word(eventsType+0x18)==0x550120);
        Check(Word(rawType+0x10)==0x550520 && Word(rawType+0x18)==0x550690);
        Check(Word(packType+0x10)==0x550d80 && Word(packType+0x18)==0x550ef0);
        for (U start:{0x1068400u,0x10686c0u}) Call(start);
        Check(!Word(0x18cfebc) && !Word(0x18d082c));
        for (U a:{0x54ff80u,0x551820u,0x551830u,0x551840u}) Call(a);
    }
    void Save(FILE* file,int count) {
        bvser32::Writer out(file);
        rules.Bind(out);
        U a=P(&out),owner[2]{};
        auto write=[&](U obj,U type) {
            U ref[]={obj,type};
            Call(0xb66e90,{0,0,0,0,0,a},{P(ref),1,0});
        };
        for (int i=0;i<count;++i) {
            auto* raw=static_cast<Raw*>(std::calloc(1,sizeof(Raw)));
            auto* pack=static_cast<Pack*>(std::calloc(1,sizeof(Pack)));
            raws.push_back(raw);
            packs.push_back(pack);
            raw->Make(rules,ArchiveName(i,false));
            pack->Make(rules,ArchiveName(i,true));
            Call(0x550330,{0,P(raw)});
            Check(raw->events.owner==P(raw));
            U r[2]{};
            Check(Call(0x5539c0,{P(&raw->events),0,0,0,P(r)})==P(r) && r[0]==P(&raw->events) && r[1]==eventsType);
            Check(Call(0x555d60,{P(raw),0,0,0,P(r)})==P(r) && r[0]==P(raw) && r[1]==rawType);
            Check(Call(0x555d70,{},{P(r)})==P(raw));
            if (i%2) write(P(raw),rawType);
            write(P(&raw->events),eventsType);
            write(P(pack),packType);
            if (!(i%2)) write(P(raw),rawType);
            write(P(&raw->events),eventsType);
            U value=P(raw);
            if (i%3==0) Check(Call(0x553960,{P(&value),a},{P(owner)})==a);
            else if (i%3==1) Call(0x5544d0,{P(&value),0,0,0,0,a},{P(owner)});
            else Check(Call(0x555940,{value,a},{P(owner)})==a);
        }
    }
    void Load(FILE* file,int count) {
        bvser32::Reader in(file);
        rules.Bind(in);
        U a=P(&in),owner[2]{};
        auto read=[&](U obj,U type) {
            U info=Call(0xb66610,{},{a,0});
            Check(Word(info)==obj && Word(info+4)==type && Word(info+16)==2);
        };
        for (int i=0;i<count;++i) {
            auto* raw=raws[i];
            rules.reply=P(raw);
            if (i%2) read(P(raw),rawType);
            read(P(&raw->events),eventsType);
            std::printf("%d %s",rules.finds,rules.lookup.c_str());
            rules.reply=i%3 ? P(packs[i]) : 0;
            read(rules.reply,packType);
            if (!(i%2)) read(P(raw),rawType);
            read(P(&raw->events),eventsType);
            std::printf(" %d %s\n",rules.finds,rules.lookup.c_str());
            U p=0;
            if (i%2) Check(Call(0x5539b0,{P(owner),a,0,0,0,P(&p)})==a);
            else Call(0x554500,{P(owner),0,0,0,a,P(&p)});
            Check(p==P(raw) && rules.finds==2*(i+1));
        }
    }
    void Drop() {
        for (auto* ptr:packs) Call(Word(packType+0x50),{},{P(ptr)});
        for (auto* ptr:raws) Call(Word(rawType+0x50),{},{P(ptr)});
        void* standalone=std::calloc(1,sizeof(Events));
        Call(0x54fd50,{},{P(standalone)});
        Call(Word(eventsType+0x50),{},{P(standalone)});
        for (auto type:{packType,rawType,eventsType}) Call(Word(type+0x50),{},{0});
        Check(!Word(Call(0x5488b0)+0x24));
    }
};
} // namespace animtest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    anim32::Register();
    int rc=animtest::Archives<animtest::Driver>(argc>1 ? std::atoi(argv[1]) : 128,"animser32.tmp");
    for (uint32_t fn:{0x109e360u,0x109e210u,0x109e1e0u,0x109e0f0u,0x109e0c0u,0x109e030u,0x109e000u,
                      0x109de90u,0x10a1950u}) Call(fn);
    return rc;
}
