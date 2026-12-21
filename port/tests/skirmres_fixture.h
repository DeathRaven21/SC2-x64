#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace skirmres {
using U=std::uint32_t;
inline U Bits(float v) { U n; std::memcpy(&n,&v,4); return n; }
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Value(U value) { std::printf("%x ",value); }
constexpr U Energy=0,Mass=1,Research=2,Slush=8,All=9;
constexpr U Id(U index) { return 201+index; }

template<class Fixture>
void Case(U i) {
    Fixture f;
    const U storage=i%8,r=(i/8)%2;
    const float amount=float(i%31)*2.875f+1.125f;
    f.Add(0,Research,1,2);
    f.Cap(storage,r,5);
    f.Credit(17,storage,r);
    f.Credit(91,storage,Research);
    f.Show(storage,Research);
    f.Show(storage,r);
    f.Spend(9,storage,Research);
    f.Spend(9,storage,r);
    f.AddResource(r);
    for (U j:{Mass,Energy}) {
        for (U k=0;k<8;++k) {
            float pct=float((i+j+3*k)%7)*.03125f;
            float cap=k==0 ? -1.f : k==7 ? 0.f:float((i+k)%34+2);
            f.Add(k,j,pct,cap);
        }
        f.Add(0,j,.875f,17);
        f.Distribute(91.f+j+amount,j);
        f.Fill(j);
        f.Show(storage,j);
    }
    f.Cap(storage,r,float(i%12+1)*.25f);
    f.Credit(5.125f,storage,r);
    f.Percent(storage,r,.125f);
    f.Adjust(storage,r,-.0625f);
    f.Credit(amount,Slush,r);
    f.Debit(400,r);
    f.Distribute(.125f,r);
    f.Show(Slush,r);
    f.Distribute(512.f,r);
    f.Show(Slush,r);
    f.Fill(r);
    f.Show(storage,r);
    for (U key:{storage,Slush,All}) {
        f.Spend(amount,key,r);
        f.Show(key,r);
    }
    f.SpendSimple(.375f,storage,r);
    f.Distribute(15.f+amount,r);
    for (U j=0;j<4;++j) {
        f.Reserve(j,amount*.25f+float(j),amount*.125f-float(j),j==2 ? All:(storage+j)%8);
        f.ShowReservation(j);
    }
    f.Reserve(1,17,9,storage);
    f.ShowReservation(1);
    f.Prune();
    for (U j=0;j<4;++j) f.ShowReservation(j);
    f.Reconcile(90.375f,r);
    f.Show(storage,r);
    f.Release(0);
    f.ReleaseId(2);
    f.ReleaseId(3);
    f.ShowReservation(2);
    f.Show(All,r);
    f.AddResource(Research);
    f.Add(Slush,Research,1.f,-1.f);
    f.Add(0,Research,.375f,.875f);
    f.FromCap(0,Research,-.125f);
    f.Distribute(1.f,Research);
    f.Show(0,Research);
    // Drain the unallocated balance first. Force both passes over multiple
    // funded categories, including capless buckets with tied balances.
    f.Spend(100000.f,All,r);
    f.Show(All,r);
    for (U k=0;k<8;++k) {
        float cap=(k+i)%3 ? float(1+(k*7+i)%23)*1.625f:-1.f;
        f.Cap(k,r,cap);
        f.Credit(float(1+(k+i)%5)*2.357f,k,r);
    }
    f.Credit(float(i%5)*.313f,Slush,r);
    f.Spend(amount*.75f,All,r);
    f.Show(All,r);
    f.Reserve(1,12.99f,8.222f,All);
    f.Release(1);
    f.Show(All,r);
    f.Spend(1000.f,All,r);
    f.Show(All,r);
    if (i%17==0) {
        f.Percent(storage,r,1.5f);
        f.Show(storage,r);
        f.Print();
    }
    std::puts("");
}
template<class Fixture>
int Run(int argc,char** argv) {
    auto n=argc>1 ? std::atoi(argv[1]):256;
    for (int i=0;i<n;++i) Case<Fixture>(U(i));
    return 0;
}
} // namespace skirmres
