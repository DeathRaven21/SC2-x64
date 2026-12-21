#include "sti_unit_arrays.h"

namespace unitarrays {
using namespace unit32;

struct Original : ArraySetup {
    Original() {
        for (U f:{0x61b730,0x61b740,0x61bab0,0x61bac0,0x61e6b0,0x61e6c0,0x61eb40,0x61eb50,0x61ef70,0x61ef80})
            Call(f);
        Arrays a{},b{};
        a.Init();
        b.Init();
        for (U j=0;j<3;++j) {
            constexpr U fn[]{0x61e480,0x61e840,0x61ed10};
            U p=b.Address(j);
            Call(fn[j],{p,p+16});
        }
        Set(a,1);
        Resize(b,1);
        Check(!b.W(0).layer && b.W(0).f1==10000);
        Check(b.A(0).activation==-1 && !b.A(0).task);
        Check(b.B(0).flag && !b.B(0).name.size);
        for (U j=0;j<3;++j) {
            constexpr U sizes[]{0x130,0x38,0x20};
            constexpr U insert[]{0x61e560,0x61e970,0x61ee10};
            auto stride=sizes[j],p=b.Address(j),q=Word(a.Address(j));
            Call(insert[j],{p},{Word(p),q,q+stride});
            if (j==2) Call(0x61b6b0,{12,p});
            else Call(j?0x61b9d0:0x61c120,{p},{12});
            Call(insert[j],{p},{Word(p),q+stride,q+2*stride});
            Call(insert[j],{p},{Word(p+4)-stride,q+2*stride,q+4*stride});
            U first=Word(p)+stride,last=first+stride;
            if (!j) Call(0x61beb0,{last},{p,first});
            else Call(j==1 ? 0x61bb80:0x61b7f0,{0,last,0,0,0,p},{first});
        }
        for (U k=0;k<3;++k) {
            Verify(b.W(k),Ordinal(1,k+1));
            Verify(b.A(k),Ordinal(1,k+1));
            Verify(b.B(k),Ordinal(1,k+1));
        }
        b.Assign(a);
        CopyHelpers(a,b);
        b.Reset(1);
        a.Reset(2);
    }
    void CopyHelpers(Arrays& a,Arrays& b) {
        U src=a.weapons[0],dst=b.weapons[0],end=a.weapons[1],stop=b.weapons[1];
        for (U f:{0x61e4a0,0x61e500}) Check(Call(f,{stop,end},{src})==dst);
        for (U f:{0x61e4d0,0x61e530}) Check(Call(f,{end,stop},{src})==dst);
        Check(Call(0x61e680,{dst,src},{end})==stop);
        Check(Call(0x61e6d0,{src,dst},{end})==stop);
        for (U j=1;j<=2;++j) {
            auto x=a.Address(j),y=b.Address(j);
            for (U f:{j==1 ? 0x61e8b0:0x61ed70,j==1 ? 0x61e940:0x61ede0})
                Check(Call(f,{},{Word(x),Word(x+4),Word(y+4)})==Word(y));
            for (U f:{j==1 ? 0x61bad0:0x61b750,j==1 ? 0x61eb60:0x61ef90})
                Check(Call(f,{},{Word(x),Word(x+4),Word(y)})==Word(y+4));
        }
        Weapon copy[2]{};
        for (auto& w:copy) w.Init();
        Call(0x61c060,{P(copy),0,0,0,0,P(copy+2)});
        copy[0].Init();
        Call(0x61c050,{0,0,0,0,P(copy)});
        Ability ab{};
        Check(Call(0x61b860,{P(&ab),0,0,0,0,a.abilities[0]})==P(&ab));
        Verify(ab,Ordinal(1,0));
        Call(0x61ba10,{0,0,0,0,P(&ab),P(&a.A(1))});
        Verify(ab,Ordinal(1,1));
        Call(0x61bb00,{0,0,0,0,P(&ab)},{0});
        U upgrade[8]{};
        Call(0x61bc00,{0,0,0,0,P(upgrade)});
        Check((upgrade[0]&255)==1 && upgrade[7]==15);
        Call(0x61b6d0,{a.upgrades[0],0,0,0,P(upgrade)});
        Call(0x61bbd0,{0,0,0,0,P(upgrade)});
        Call(0x61b560,{a.upgrades[0],0,0,0,P(upgrade)});
        Call(0x61b780,{0,0,0,0,P(upgrade)});
    }
    void Save(FILE* f,U n) {
        bvser32::Writer a(f);
        Bind(a);
        Arrays v{},dest{};
        v.Init();
        dest.Init();
        for (U i=0;i<n;++i) {
            if (i%5==1) v.Reset(i);
            Set(v,i);
            Arrays copy{};
            copy.Copy(v);
            dest.Assign(copy);
            VerifyArrays(copy,i);
            VerifyArrays(dest,i);
            copy.Reset(i);
            for (U j=0;j<3;++j) {
                U p=v.Address(j),out=P(&a),t=vectors[j];
                constexpr U write[]{0x619d40,0x619e60,0x619ea0};
                constexpr U direct[]{0x61a710,0x61a8d0,0x61a940};
                switch (i%4) {
                case 0: a.Write(t,reinterpret_cast<void*>(p)); break;
                case 1: Call(Word(t+20),{},{out,p,1,0}); break;
                case 2: Check(Call(write[j],{0,0,0,0,0,out},{p,0})==out); break;
                case 3: Call(direct[j],{},{out,p,0}); break;
                }
            }
        }
        dest.Reset();
        v.Reset();
    }
    void Load(FILE* f,U n) {
        bvser32::Reader a(f);
        Bind(a);
        Arrays v{};
        v.Init();
        for (U i=0;i<n;++i) {
            if (i%5==1) v.Reset(i);
            for (U j=0;j<3;++j) {
                U p=v.Address(j),in=P(&a),t=vectors[j];
                constexpr U read[]{0x619b00,0x619c10,0x619c50};
                constexpr U direct[]{0x61a6e0,0x61a8a0,0x61a910};
                switch (i%4) {
                case 0: a.Read(t,reinterpret_cast<void*>(p)); break;
                case 1: Call(Word(t+28),{},{in,p,1,0}); break;
                case 2: Check(Call(read[j],{in},{p,0})==in); break;
                case 3: Call(direct[j],{0,0,0,0,in},{p,0}); break;
                }
            }
            VerifyArrays(v,i);
        }
        v.Reset();
    }
};
} // namespace unitarrays

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<unitarrays::Original>(argc>1 ? std::atoi(argv[1]) : 256,"stiunitarrays32.tmp");
}
