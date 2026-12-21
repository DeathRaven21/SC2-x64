#include "sti_collections.h"

namespace stivectors {
using sti32::Collections;
using sti32::Word;
struct Original : sti32::CollectionSetup {
    Original() {
        Collections v{};
        v.Init();
        Call(0x6124b0,{P(v.attach),P(v.attach+4)});
        Call(0x612310,{P(v.uv),P(v.uv+4)});
        Resize(v,1,0);
        Call(0x612150,{Item(v,0,0)});
        Call(0x611ed0,{Item(v,1,0)});
        Call(0x6120e0,{Item(v,2,0)});
        Call(0x611ce0,{Item(v,3,0)});
        Expect(v,0,Default());
        U ids[]{10,11};
        sti32::UV uv[2]{{{},10},{{},11}};
        Call(0x611f60,{4,P(ids),0,0,0,v.attach[0]},{P(v.attach),P(ids+2)});
        Call(0x611d50,{4,0,0,0,0,P(v.uv)},{v.uv[0],P(uv),P(uv+2)});
        Check(Word(Item(v,0,1))==11 && Word(Item(v,2,0)+24)==10);
        Call(0x612090,{v.attach[0],v.attach[0]+4,0,0,0,P(v.attach)});
        Call(0x611e90,{v.uv[0],0,v.uv[0]+28},{P(v.uv)});
        Call(0x612010,{7,0,P(v.attach)});
        Call(0x611dd0,{P(v.uv)},{7});
        Check(Call(0x611f20,{0,P(v.attach)})==7 && Call(0x611d00,{P(v.uv)})==7);
        Check(Word(Item(v,0,0))==11 && Word(Item(v,2,0)+24)==11);
        Check(Word(Item(v,0,1))==0xf0000000u && Word(Item(v,2,1)+24)==~0u);
        v.Drop(0);
    }
    void Copy(Collections& v,Collections& dst,U i) {
        if (i%6==0) {
            dst.Drop(i);
            Check(Call(0x611b60,{0,P(v.ornaments)},{P(dst.ornaments)})==P(dst.ornaments));
            Check(Call(0x611960,{},{P(dst.animations),P(v.animations)})==P(dst.animations));
        } else {
            Check(Call(0x60e5c0,{P(dst.ornaments),0,0,0,P(v.ornaments)})==P(dst.ornaments));
            Check(Call(0x60e720,{P(dst.animations)},{P(v.animations)})==P(dst.animations));
        }
        auto n=Count(i);
        Check(Call(0x612130,{P(dst.ornaments)})==n && Call(0x6120c0,{P(dst.animations)})==n);
        Check(Call(0x612110,{P(v.uv)})==n && Call(0x612160,{0,P(v.attach)})==n);
        Call(0x60d980,{0,P(v.ornaments),P(dst.ornaments)});
        Call(0x60da90,{P(v.animations),0,P(dst.animations)});
        for (U k=0;k<n;++k) Expect(v,k,Sample(i,k));
        if (i%5==2) {
            Call(0x60e890,{0,0,0,0,P(dst.ornaments)});
            Call(0x60e8c0,{P(dst.animations)});
        }
    }
    void Save(FILE* f,U n) {
        auto resource=Animation();
        U ref[2]{},r[2]{};
        Check(Call(0x6117b0)==meshRef[1]);
        Check(Call(0x611550,{P(mesh),0,0,0,P(ref)})==P(ref));
        Check(Call(0x611510,{},{P(ref)})==P(mesh));
        Check(Call(0x6115a0,{},{P(r),P(resource.ptr)})==P(r));
        Check(Call(0x611560,{},{P(r)})==P(resource.ptr));
        bvser32::Writer a(f);
        Bind(a);
        Collections dst{};
        dst.Init();
        Collections v{};
        v.Init();
        for (U i=0;i<n;++i) {
            if (i%3==1) v.Reset(i/3);
            Prepare(*this,v,resource,i);
            Copy(v,dst,i);
            for (U j=0;j<4;++j) {
                U p=v.Address(j),t=vectors[j],out=P(&a);
                U save=Word(t+20);
                constexpr U write[]{0x610820,0x610860,0x6108a0,0x610960};
                constexpr U direct[]{0x610bb0,0x610c20,0x610c90,0x610de0};
                switch (i%4) {
                case 0: a.Write(t,reinterpret_cast<void*>(p)); break;
                case 1: Call(save,{},{out,p,1,0}); break;
                case 2: Check(Call(write[j],{0,0,0,0,0,out},{p,0})==out); break;
                case 3: Call(direct[j],{},{out,p,0}); break;
                }
            }
        }
        U owner[2]{};
        Check(Call(0x611220,{P(&resource),P(owner)},{P(&a)})==P(&a));
        dst.Drop(0);
        v.Drop(1);
        Call(0x5daf60,{P(&resource)});
    }
    void Load(FILE* f,U n) {
        seen={};
        bvser32::Reader a(f);
        Bind(a);
        Collections v{};
        v.Init();
        for (U i=0;i<n;++i) {
            if (i%3==1) v.Reset(i/3);
            for (U j=0;j<4;++j) {
                U p=v.Address(j),t=vectors[j],in=P(&a);
                U load=Word(t+28);
                constexpr U read[]{0x610690,0x6106d0,0x610710,0x6107d0};
                constexpr U direct[]{0x610b80,0x610bf0,0x610c60,0x610db0};
                switch (i%4) {
                case 0: a.Read(t,reinterpret_cast<void*>(p)); break;
                case 1: Call(load,{},{in,p,1,0}); break;
                case 2: Check(Call(read[j],{in},{p,0})==in); break;
                case 3: Call(direct[j],{0,0,0,0,in},{p,0}); break;
                }
            }
            Verify(v,i);
        }
        sti32::Ref alias{};
        U owner[2]{};
        Check(Call(0x6110a0,{},{P(&a),P(&alias),P(owner)})==P(&a));
        Check(alias.ptr && (!seen.ptr || (seen.ptr==alias.ptr && seen.control==alias.control)));
        Call(0x5daf60,{P(&alias)});
        v.Drop(0);
    }
};
} // namespace stivectors

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<stivectors::Original>(argc>1 ? std::atoi(argv[1]) : 256,"sticollections32.tmp");
}
