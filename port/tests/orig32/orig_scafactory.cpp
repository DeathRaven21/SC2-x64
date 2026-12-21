#include "aniresource.h"
#include "../sca_fixture.h"

namespace {
using namespace ani32;

struct Driver {
    U type;
    Driver() {
        input=&scatest::file;
        Setup();
        for (U f:{0x106a5e0u,0x106a600u,0x106a630u,0x106a670u,0xb661b0u}) Call(f);
        type=Lookup(0x153b6c0);
        Check(type==0x18d3530 && group=="anims" && prefetchType==type);
        Metadata(type,0x34,0x5d9d80);
        for (U f:{0x5da220u,0x5da270u,0x5da720u,0x5da2a0u,
                  0x5da370u,0x5da3a0u,0x5da780u,0x5da3d0u}) Call(f);
        Check(Word(type+16)==0x5da250 && Word(type+24)==0x5da400 && Word(type+0x50)==0x5dabd0);
        Call(0x5dabd0,{},{0});
        for (U f:{0x5dabd0u,0x5daf10u,0x5dadd0u}) {
            U p=Call(0xefe00e,{},{0x34});
            Call(0x5d9dd0,{p});
            if (f==0x5dabd0) Call(f,{},{p});
            else Call(f,{0,0,0,0,p});
        }
        for (U f:{0x5da5f0u,0x5da630u}) {
            Factory local{};
            Check(Call(f,{0,0,0,0,P(&local)})==P(&local));
            Check(active==&local && local.table==(f==0x5da5f0 ? 0x135ed7cu : 0x135ed9cu));
            Call(0x5da670,{P(&local)});
        }
        Call(0x5da590);
        Check(active && P(active)==Word(0x18ca4fc));
        Call(0x5da7e0,{0,P(active)});
        Check(active->type==type && active->preload==type);
        group.clear();
        Call(0x5dab60);
        Check(group=="anims" && prefetchType==type && Call(0x5dabb0)==type);
    }
    ~Driver() {
        U a=P(active);
        Call(0x5da670,{a});
        Call(0xbbc8a0,{},{a});
        Check(!active);
        for (U f:{0x10a1cf0u,0x10a1cc0u,0x10a1c60u}) Call(f);
    }
    static void Validate(U p) {
        Check(p && reinterpret_cast<stats32::Text*>(p)->c_str()==Resolve(Name(".sca").c_str()));
        Check(Word(p+0x28)-Word(p+0x24)==input->size());
    }
    void Save(FILE* f,U n) {
        std::vector<Ref> keep;
        bvser32::Writer out(f);
        for (sequence=0;sequence<n;++sequence) {
            scatest::Generate(sequence);
            auto name=Name(".sca"),physical=Resolve(name.c_str());
            Ref loaded{},stage{},final{};
            Check(Call(0x5dabf0,{},{P(&loaded),P(name.c_str())})==P(&loaded));
            Call(0x5da9b0,{0,P(active)},{P(&stage),P(physical.c_str()),type});
            Check(stage.control && stage.control->strong==1);
            ++stage.control->strong;
            Call(0x5daa60,{0,P(active)},{P(&final),P(physical.c_str()),type,P(stage.ptr),P(stage.control),type});
            Check(lastRead==physical && loaded.ptr!=stage.ptr && stage.ptr==final.ptr);
            Check(final.control==stage.control && final.control->strong==2);
            Validate(P(loaded.ptr));
            Validate(P(final.ptr));
            Check(!Call(0x5daed0,{0,P(final.control)},{0}));
            Call(0x5da6b0,{P(&stage)});
            Check(!stage.ptr && !stage.control && final.control->strong==1);
            Call(0x5daf60,{P(&final)});
            Write(out,P(loaded.ptr),type);
            Write(out,P(loaded.ptr),type);
            Write(out,0,type);
            keep.push_back(loaded);
        }
        for (auto& entry:keep) Call(0x5daf60,{P(&entry)});
    }
    void Load(FILE* f,U n) {
        bvser32::Reader in(f);
        for (sequence=0;sequence<n;++sequence) {
            if (Missing()) scatest::file.clear();
            else scatest::Generate(sequence);
            auto p=ReadAlias(in,type);
            Check(bool(p)!=Missing());
            if (p) Validate(p);
        }
    }
};
} // namespace
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<Driver>(argc>1 ? std::atoi(argv[1]) : 128,"scafactory32.tmp");
}
