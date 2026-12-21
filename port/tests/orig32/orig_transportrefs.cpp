#include "transport_archive.h"
#include "entity_catch.h"
#include "../transportrefs_fixture.h"

namespace transportrefs {
using namespace bvser32;
struct Original {
    U transport=0,formationType=0;
    U locator[5]{0,0,0,0x153efbc,0},vt[2]{P(locator),0};
    U formations[count][4]{};
    static void Descriptor(U id,U size,U destroy) {
        U type=bptest::Describe(id,size);
        Check(Slot(type,2)==destroy);
        for (U release:{0,1}) {
            U local[26]{};
            U p=release?Call(0xefe00e,{},{sizeof local}):P(local);
            Call(0xb5cb00,{0,p});
            Word(p)=Word(type);
            for (U off:{0x2c,0x3c}) {
                U data=Call(0xefe00e,{},{20});
                Word(p+off)=Word(p+off+4)=data;
                Word(p+off+8)=data+20;
            }
            Check(Call(destroy,{0,p},{release})==p);
            if (!release) {
                Check(local[0]==0x131f4a4);
                for (U j:{11,12,13,15,16,17}) Check(!local[j]);
            }
        }
        bptest::ReleaseType(type);
    }
    static void Reference(U code,U object,U type) {
        for (U p:{object,U(0)}) {
            U ref[2]{1,1};
            Check(Call(code,{p,0,0,0,P(ref)})==P(ref));
            Check(ref[0]==p && ref[1]==type);
        }
    }
    Original() {
        transport32::SetupRecords();
        for (U f:{0xb5ea60,0x106bf70,0x106bf90,0x106bfb0,0x106bff0,0x106c010}) Call(f);
        transport32::RegisterTransport();
        Call(0xb661b0);
        Descriptor(0x1546a48,8,0x6ad2f0);
        Descriptor(0x1546a84,12,0x6ad350);
        Descriptor(0x1546af8,16,0x6ad410);
        Descriptor(0x15469f0,16,0x6ad470);
        Descriptor(0x1546b68,12,0x6ad4d0);
        U info[6]{},attachment[4]{},bone[5]{};
        Call(0x6a6f70,{},{0,0,0,P(info)});
        transport=info[0];
        Check(transport && info[1]==Lookup(0x15469c8));
        Reference(0x6ac450,transport,info[1]);
        Reference(0x6ac4c0,P(attachment),Lookup(0x1546934));
        Reference(0x6ac4f0,P(bone),Lookup(0x1546960));
        formationType=Lookup(0x153efbc);
        for (auto& f:formations) {
            f[0]=P(vt+1);
            f[2]=f[3]=P(f+2);
        }
        using entitycatch32::CheckHandler;
        CheckHandler(0x1451a54,0x6abd34,0x6abcfc);
        CheckHandler(0x14519e4,0x6abf56,0x6abf1c,-24);
        CheckHandler(0x1451974,0x6ac184,0x6ac14c);
        CheckHandler(0x1451904,0x6ac3a4,0x6ac36c,-24);
    }
    ~Original() {
        Call(0x6ac420,{},{transport});
        transport32::FinishTransport();
        entityset32::Release();
    }
    U At(U i,U j) { U n=Selected(i,j); return n?P(formations[n-1]):0; }
    void Save(FILE* file,U i) {
        Writer writer(file);
        U owner[2]{};
        for (auto& f:formations) {
            U ref[]{P(f),formationType};
            Call(0xb67050,{P(ref),0,0,0,0,P(&writer)});
        }
        for (U j=0;j<Items(i);++j)
            Check(Call(0x6afdf0,{P(owner),At(i,j)},{P(&writer)})==P(&writer));
    }
    void Load(FILE* file,U i) {
        Reader reader(file);
        U owner[2]{},p=P(formations);
        for (auto& f:formations) {
            U ref[]{P(f),formationType};
            Call(0xb668c0,{0,0,0,0,0,P(&reader)},{P(ref)});
        }
        for (U j=0;j<Items(i);++j) {
            Check(Call(0x6af750,{P(owner),P(&reader),0,0,0,P(&p)})==P(&reader));
            Check(p==At(i,j));
        }
    }
};
} // namespace transportrefs
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return entityser::Run<transportrefs::Original>(argc>1?std::atoi(argv[1]):512);
}
