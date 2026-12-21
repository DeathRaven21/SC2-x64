#include "bvser.h"
#include "blueprint_types.h"
#include "../occupancyser_fixture.h"

namespace occupancyser {
using namespace bvser32;
struct Original {
    U type;
    std::vector<U> storage=std::vector<U>(2*(0x50178/4));
    U Grid(U k) { return k==2 ? 0:P(storage.data()+k*(0x50178/4)); }
    Original() {
        Redirect();
        // 0x83e9f0 is a bare return. The apparent reference at 0xcd2a30
        // crosses a short conditional branch and the following jump.
        Check(Call(0x83e9f0,{0x5a17ca11})==0x5a17ca11);
        Call(0x107eac0);
        Check(Call(0x83ea80)==0x18e3cfc);
        Call(0x83eab0);
        Check(Call(0x83ee30)==0x18e3cfc);
        Call(0x83eae0);
        Call(0x107eae0);
        Call(0xb661b0);
        type=bptest::Describe(0x155a8e0,0x50178);
        bptest::ReleaseType(type);
        U data[26]{};
        Call(0xb5cb00,{0,P(data)});
        data[0]=Word(type);
        Call(0x83e9b0,{0,0,0,0,P(data)});
        Check(data[0]==0x131f4a4);
    }
    ~Original() {
        Call(0x10b0ec0);
        Call(0x10b0e60);
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            Writer a(f);
            U owner[2]{};
            for (U j=0;j<2;++j) {
                U p=Grid(j);
                if (i%6==0) a.Write(type,reinterpret_cast<void*>(p));
                if (i%6==1) Check(Call(0x88dbb0,{0,0,0,0,0,P(&a)},{p,P(owner)})==P(&a));
                if (i%6==2) Call(0x88ecc0,{},{P(&a),p,P(owner)});
                if (i%6==3) Call(0x83f680,{p,0,0,0,0,P(&a)});
                if (i%6==4) Call(0x83f380,{p,0,0,0,0,P(&a)});
                if (i%6==5) Call(0x83f4c0,{p,0,0,0,0,P(&a)});
            }
            for (U j=0;j<3;++j) {
                U ref[2]{},p=Grid(Pick(i,j));
                Check(Call(0x83f6c0,{p,0,0,0,P(ref)})==P(ref) && ref[0]==p && ref[1]==type);
                Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),1,P(owner)});
            }
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            Reader a(f);
            U owner[2]{};
            for (U j=0;j<2;++j) {
                U p=Grid(j);
                Word(p+0x50174)=i^0xa51ce;
                if (i%6==0) a.Read(type,reinterpret_cast<void*>(p));
                if (i%6==1) Check(Call(0x88d8d0,{P(&a)},{p,P(owner)})==P(&a));
                if (i%6==2) Call(0x88ec90,{0,0,0,0,P(&a)},{p,P(owner)});
                if (i%6==3) Call(0x83f640,{p,0,0,0,0,P(&a)});
                if (i%6==4) Call(0x83f340,{p,0,0,0,0,P(&a)});
                if (i%6==5) Call(0x83f480,{p,0,0,0,0,P(&a)});
                Check(Word(p+0x50174)==(i^0xa51ce));
            }
            for (U j=0;j<3;++j) {
                U p=Grid(Pick(i,j));
                U info=Call(0xb66610,{},{P(&a),P(owner)});
                Check(Word(info)==p && (!p || Word(info+4)==type));
            }
        }
    }
};
} // namespace occupancyser

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<occupancyser::Original>(argc>1?std::atoi(argv[1]):512,"occupancy32.tmp");
}
