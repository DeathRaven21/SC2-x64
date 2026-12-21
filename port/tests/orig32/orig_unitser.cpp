#include "unit_archive.h"
#include "../entityser_fixture.h"

namespace entityser {
using namespace bvser32;
struct Original : unitarchive32::World {
    static float& Float(U p) { return *reinterpret_cast<float*>(p); }
    static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
    // Direct out-of-line pointer adapters. A matching reference leaves the
    // address alone. A null reference remains null even with a type tag.
    static void Helpers(U archive,bool reading,U which) {
        U owner[2]{},slot=1;
        U ring[2]{},node[2]{P(ring),P(ring)};
        ring[0]=ring[1]=P(node);
        Call(0x795870,{P(node)});
        Check(ring[0]==P(ring) && ring[1]==P(ring) && node[0]==P(node) && node[1]==P(node));
        if (reading) {
            for (U f:{0x7ace10,0x7aceb0,0x7acf50,0x7acff0,0x7ad090,0x7ad130,0x7ad1d0,
                      0x7ad270,0x7ad310,0x7ad3b0,0x7ad450,0x7ad6b0,0x7acd70}) {
                slot=1;
                if (f==0x7ad6b0 && which%3) {
                    slot=0;
                    if (which%3==1) Check(Call(0x7abf80,{archive,0,0,0,P(&slot)},{P(owner)})==archive);
                    else Call(0x7acbd0,{0,0,0,0,P(&slot),archive},{P(owner)});
                    Check(!slot);
                } else Check(Call(f,{P(owner),0,0,0,0,archive},{P(&slot)})==archive && !slot);
            }
        } else {
            for (U f:{0x7ace80,0x7acf20,0x7acfc0,0x7ad060,0x7ad100,0x7ad1a0,0x7ad240,
                      0x7ad2e0,0x7ad380,0x7ad420,0x7ad4c0,0x7ad720,0x7acde0})
                Check(Call(f,{P(owner),0},{archive})==archive);
            constexpr U casts[][2]{
                {0x7ad930,0x1551f70},
                {0x7adb10,0x1545e24},
                {0x7add00,0x1541e3c},
                {0x7adef0,0x1541e90},
                {0x7ae0e0,0x15423f0},
                {0x7ae2d0,0x15451d8},
                {0x7ae4c0,0x15469a8},
                {0x7aec40,0x1542f8c},
                {0x7ad750,0x1551f50}};
            for (auto& c:casts) {
                U r[]{P(&slot),Lookup(c[1])};
                Check(r[1] && Call(c[0],{},{P(r)})==r[0]);
                r[0]=0;
                Check(!Call(c[0],{},{P(r)}));
            }
        }
    }
    void Populate(U p,U i) {
        Word(p+0x198)=i+1;
        Word(p+0x19c)=P(blueprint);
        Word(p+0x1e0)=i%6;
        for (U j=0;j<2;++j) if (i&(1u<<j)) {
            U q=Word(p+0x75c+4*j)=Call(0xefe00e,{},{44});
            Check(Call(0x794c10,{},{q,p})==q);
            Word(q+0x1c)=i%9;
            Word(q+0x20)=j+1;
            Word(q+0x24)=i+500*j;
            Byte(q+0x28)=0;
        }
        if (i&4) {
            U list=Word(p+0x764)=Call(0xefe00e,{},{20});
            Check(Call(0x794d80,{p,0,0,0,list})==list);
        }
        Word(p+0x818)=i*7-1;
        Float(p+0x2e8)=Scalar(i);
        Float(p+0x98c)=Scalar(i+1);
        Byte(p+0x9a8)=i;
        Float(p+0x828)=Scalar(i+4);
        Float(p+0x868)=Scalar(i+5);
        Word(p+0x820)=i*19-7;
        for (U k=0;k<3;++k) Float(p+0x7a4+k*4)=Scalar(i+k+2);
        for (U k=0;k<5;++k) Float(p+0x8a0+k*4)=Scalar(i+k+9);
        Word(p+0x898)=i*41;
        Byte(p+0x89c)=i&1;
        Word(p+0x978)=i*17-117;
        for (U k:{0x9a9,0x9aa,0x9ad,0x9ae,0x9af,0x9b0,0x9b1,0x9b3,0x9b4})
            Byte(p+k)=bool(i&(1u<<(k%9)));
        // Remove the +4 cache link from both the head and the interior.
        Call(0x664000,{p+0x890,p});
        if (i&1) Call(0x664000,{p+0x774,p});
        Call(0x795890,{0,p+0x88c});
        Check(Word(p+4)==(i&1?p+0x774:0) && !Word(p+0x778));
        Word(p+0x890)=Word(p+0x894)=0;
        if (i&2) Call(0x664000,{p+0x77c,p});
        if (i&4) Call(0x664000,{p+0x784,p});
        if (i&8) Call(0x664000,{p+0x78c,p+8});
        if (i&16) Call(0x664000,{p+0x794,p+8});
        if (i&32) Call(0x664000,{p+0x890,p});
        U count=i%33,vec=p+0x8c8,list=Lookup(0x1551d08);
        U idx=Call(Slot(list,6),{0,list});
        Call(Slot(idx,2),{0,idx},{vec,count});
        for (U j=0;j<count;++j) if (j%3) Call(0x664000,{Word(vec)+8*j,p+8});
    }
    void Retire(U p,U i) {
        if (i%3==0) Drop(p);
        else {
            Word(p+0x198)=Allocate(0);
            if (i%3==1) Call(0x7aef20,{0,p+0x3c},{1});
            else Call(0x7aef70,{0,p+8},{1});
        }
    }
    void Save(FILE* f,U i) {
        U p=Call(0xefe00e,{},{0x9b8});
        std::memset(reinterpret_cast<void*>(p),0,0x9b8);
        Check(Call(0x795480,{},{p,sim})==p);
        Populate(p,i);
        {
            Writer a(f);
            Bind(P(&a),false);
            U ref[2]{},owner[2]{};
            Check(Call(0x7a6e00,{p,0,0,0,P(ref)})==P(ref) && ref[0]==p && ref[1]==unit);
            if (i%4==0) Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
            else {
                U result[2]{};
                Call(0x7a1950,{0,0,0,0,0,P(&a)},{p,P(result)});
                Check(result[0]==1);
                Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
                Call(0x7a1b20,{},{P(&a),p,i%3,P(owner)});
            }
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),1,P(owner)});
            if (i%13==0) Helpers(P(&a),false,i);
        }
        Retire(p,i);
    }
    void Load(FILE* f,U i) {
        U p;
        {
            Reader a(f);
            Bind(P(&a),true);
            U owner[2]{};
            if (i%4==0) {
                U info=Call(0xb66610,{},{P(&a),P(owner)});
                p=Word(info);
                Check(p && Word(info+4)==unit);
                Word(info+16)=2;
            } else {
                U result[6]{};
                Call(0x7a1a30,{},{P(&a),i%3,P(owner),P(result)});
                p=result[0];
                Check(p && result[1]==unit && result[4]==1);
                Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(result)});
                Call(0x7a1b00,{},{P(&a),p,i%3,P(owner)});
            }
            Check(Word(Call(0xb66610,{},{P(&a),P(owner)}))==p);
            if (i%13==0) Helpers(P(&a),true,i);
        }
        Check(Word(p+0x1ac)==sim && Word(p+0x198)==i+1 && Word(p+0x19c)==P(blueprint));
        Check(Word(p+0x818)==i*7-1 && Float(p+0x2e8)==Scalar(i));
        Check(Float(p+0x98c)==Scalar(i+1) && Byte(p+0x9a8)==i%256 && Byte(p+0x9b2));
        for (U j=0;j<2;++j) {
            U q=Word(p+0x75c+4*j);
            Check(bool(q)==bool(i&(1u<<j)));
            if (q) {
                Check(Word(q+8)==p && Word(q+0x1c)==i%9 && Word(q+0x20)==j+1);
                Check(Word(q+0x24)==i+500*j && Byte(q+0x28));
            }
        }
        U il=Word(p+0x764);
        Check(bool(il)==bool(i&4) && (!il || Word(il)==p));
        Check(Word(p+0x1e0)==i%6 && Word(p+0x820)==i*19-7 && Float(p+0x828)==Scalar(i+4));
        Check(Float(p+0x868)==Scalar(i+5) && Word(p+0x898)==i*41 && Word(p+0x978)==i*17-117);
        for (U j=0;j<3;++j) Check(Float(p+0x7a4+4*j)==Scalar(i+j+2));
        for (U j=0;j<5;++j) Check(Float(p+0x8a0+4*j)==Scalar(i+j+9));
        for (U k:{0x9a9,0x9aa,0x9ad,0x9ae,0x9af,0x9b0,0x9b1,0x9b3,0x9b4})
            Check(Byte(p+k)==bool(i&(1u<<(k%9))));
        Check(Word(p+0x774)==(i&1?p+4:0) && Word(p+0x77c)==(i&2?p+4:0) && Word(p+0x784)==(i&4?p+4:0));
        Check(Word(p+0x78c)==(i&8?p+12:0) && Word(p+0x794)==(i&16?p+12:0) && Word(p+0x890)==(i&32?p+4:0));
        Check(Word(p+0x8cc)-Word(p+0x8c8)==8*(i%33));
        for (U j=0;j<i%33;++j) Check(Word(Word(p+0x8c8)+8*j)==(j%3?p+12:0));
        Retire(p,i);
    }
};
} // namespace entityser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    unitarchive32::RegisterUnit();
    int rc=entityser::Run<entityser::Original>(argc>1?std::atoi(argv[1]):512);
    unitarchive32::FinishUnit();
    return rc;
}
