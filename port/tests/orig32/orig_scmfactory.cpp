#include "scm_factory.h"

namespace {
using namespace ani32;

struct Driver : scm32::Registry {
    Driver() {
        for (U f=0x106a580;f<0x106a5e0;f+=16) Call(f);
        Check(!Word(0x18d3504));
        Check(Word(0x18d3508)==0x1688114 && Word(0x18d3518)==0x1688114);
        Check(Word(0x18d350c)==0x168811c && Word(0x18d3510)==0x168811c && Word(0x18d3514)==0x168811c);
        Call(0x10a1c40);
        Check(Word(base+8)==0x28 && !Word(base+0x10) && !Word(base+0x18));
        std::printf("%s %u\n",reinterpret_cast<char*>(Call(Slot(base,3),{0,base})),Word(base+12));
        U tmp[25]{};
        Call(0xb5cb00,{0,P(tmp)});
        tmp[0]=Word(base);
        Call(0x5ecba0,{0,0,0,0,P(tmp)});
        Check(tmp[0]==0x131f4a4);
        Call(0xb5cb00,{0,P(tmp)});
        tmp[0]=Word(base);
        Call(0x5ecb40,{0,P(tmp)},{0});
        for (U f:{0x5d71d0u,0x5ed950u}) {
            Call(0xb5cb00,{0,P(tmp)});
            Call(f,{P(tmp)});
            Check(tmp[11] && Word(tmp[11]+4)==base);
            Call(0x5ecba0,{0,0,0,0,P(tmp)});
        }
        U state[2]{0,1};
        Call(0x5eda00,{P(state)});
        Check(state[0]==2 && !state[1]);
        Metadata(root,0x28,0x5ed910);
        Metadata(resource,0x44,0x5d7190);
        Metadata(mesh,0xac,0x5d7600);
        for (U type:{resource,root}) {
            U b=Word(type+0x2c);
            Check(b && Word(type+0x30)==b+20 && Word(b+4)==base && !Word(b+8));
        }
        for (U f:{0x5d71e0u,0x5d7230u,0x5d8ba0u,0x5d7260u,
                  0x5d7330u,0x5d7360u,0x5d8c00u,0x5d7390u,
                  0x5d8580u,0x5d85d0u,0x5d8ca0u,0x5d8600u,
                  0x5d86d0u,0x5d8700u,0x5d8d00u,0x5d8730u,
                  0x5ed960u,0x5ed9a0u,0x5f2300u,0x5ed9d0u,
                  0x5eda10u,0x5eda40u,0x5f2360u,0x5eda70u}) Call(f);
        Check(Call(0x5d9220)==resource && Call(0x5d9240)==mesh && Call(0x5d97a0)==base);
        Check(Call(0x5f49f0)==root);
        Call(0x5d90e0);
        Check(prefetchType==mesh && group=="models");
        for (U f:{0x5d92e0u,0x5d9530u,0x5f6e60u}) Call(f,{},{0});
        U previous=P(active);
        active=nullptr;
        for (U f:{0x5d8a20u,0x5d8a60u}) {
            Factory local{};
            Check(Call(f,{0,0,0,0,P(&local)})==P(&local));
            Check(active==&local && local.table==(f==0x5d8a20 ? 0x135ecacu : 0x135ecccu));
            Call(0x5d8aa0,{P(active)});
        }
        active=reinterpret_cast<Factory*>(previous);
    }
    static bool Skeleton() { return sequence%2 && !Missing(); }
    void Save(FILE* f,U n) {
        bvser32::Writer out(f);
        Ref def{};
        Call(0x5edb80,{0,0,0,0,P(&def)});
        Write(out,P(def.ptr),root);
        Write(out,P(def.ptr),root);
        Write(out,0,root);
        Call(0x5d74e0,{P(&def)});
        std::vector<Ref> keep;
        for (sequence=0;sequence<n;++sequence) {
            scmtest::Generate(sequence);
            auto name=Name(".scm"),path=Resolve(name.c_str());
            Ref loaded{},stage{},final{};
            Check(Call(0x5d9300,{},{P(&loaded),P(name.c_str()),0})==P(&loaded));
            Check(loaded.ptr && loaded.control->strong==1 && lastRead==path);
            if (!sequence) {
                U p=P(loaded.ptr);
                Ref empty{loaded.ptr,loaded.control};
                Call(0x5d8b90,{P(&empty)});
                Check(!empty.ptr && !empty.control);
                U names[4]{};
                Call(0x5d8c60,{P(names)});
                Call(0x5d84c0,{},{p,P(names)});
                Check(names[2]-names[1]==Word(p+0x50)*4);
                Call(0x5d8c70,{0,0,0,0,P(names)});
                Check(!names[1] && !names[2] && !names[3]);
                U raw=Call(0xefe00e,{},{0xac});
                Call(0x5d7650,{},{raw,P(path.c_str()),p+0x24});
                Call(0x5d9530,{},{raw});
                raw=Call(0xefe00e,{},{0x44});
                Call(0x5d6fa0,{},{raw,p+8,p});
                Call(0x5d92e0,{},{raw});
                raw=Call(0xefe00e,{},{0x28});
                std::memset(reinterpret_cast<void*>(raw),0,0x28);
                Word(raw)=0x135fe54;
                Call(0x5f6e60,{},{raw});
            }
            Call(0x5d8f30,{0,P(active)},{P(&stage),P(path.c_str()),mesh});
            Check(stage.control && stage.control->strong==1 && stage.ptr!=loaded.ptr);
            ++stage.control->strong;
            Call(0x5d8fe0,{0,P(active)},{P(&final),P(path.c_str()),mesh,P(stage.ptr),P(stage.control),mesh});
            Check(stage.ptr==final.ptr && stage.control==final.control && stage.control->strong==2);
            Call(0x5d9c40,{P(&stage)});
            Call(0x5d9c40,{P(&final)});
            if (Skeleton()) {
                U p=Word(P(loaded.ptr)+0x2c);
                Write(out,p,resource);
                Write(out,p,resource);
                Write(out,0,resource);
            } else {
                Ref empty{};
                for (auto* r:{&loaded,&loaded,&empty})
                    Check(Call(0x5fcea0,{P(r),0},{P(&out)})==P(&out));
            }
            keep.push_back(loaded);
        }
        for (auto& r:keep) Call(0x5d9c40,{P(&r)});
    }
    void Load(FILE* f,U n) {
        bvser32::Reader in(f);
        Check(ReadAlias(in,base)==0x18f99fc);
        for (sequence=0;sequence<n;++sequence) {
            if (Missing()) scmtest::file.clear();
            else scmtest::Generate(sequence);
            auto name=Resolve(Name(".scm").c_str());
            if (Skeleton()) {
                U p=ReadAlias(in,base);
                Check(p && Word(p)==0x135ec04 && reinterpret_cast<stats32::Text*>(p+40)->c_str()==name);
            } else {
                Ref first{},second{};
                for (auto* r:{&first,&second}) Check(Call(0x5fcd20,{},{P(&in),P(r),0})==P(&in));
                Check(bool(first.ptr)!=Missing() && first.ptr==second.ptr && first.control==second.control);
                if (first.ptr) {
                    Check(first.control->strong==3 && reinterpret_cast<stats32::Text*>(P(first.ptr)+8)->c_str()==name);
                    U ref[]{P(first.ptr),mesh};
                    Check(Call(0x5fd120,{},{P(ref)})==P(first.ptr));
                }
                Call(0x5fcd20,{},{P(&in),P(&second),0});
                Check(!second.ptr && !second.control);
                Call(0x5d9c40,{P(&first)});
            }
        }
    }
};
} // namespace
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<Driver>(argc>1 ? std::atoi(argv[1]) : 128,"scmfactory32.tmp");
}
