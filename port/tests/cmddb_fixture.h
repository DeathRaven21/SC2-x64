#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace commanddb {
using U=std::uint32_t;
inline void Check(bool v) { if (!v) std::abort(); }
inline void Show(U n) { std::printf("%x,",n); }
inline U Bits(float n) { U x; std::memcpy(&x,&n,4); return x; }
constexpr const char* setup=R"(payload={"command",3.25,"group\000metadata"})";
inline void Data(const char* data,U n) {
    Show(n);
    for (U i=0;i<n;i+=7) Show(static_cast<unsigned char>(data[i]));
}
constexpr U participants=8;
constexpr U maxIssued=16;

template<class State> int Cases(int count) {
    for (int k=0;k<count;++k) {
        State s;
        U n=U(k),ids[maxIssued]{};
        U total=7+n%8;
        s.Begin(n*31);
        for (U i=0;i<participants;++i)
            s.Configure(i,(i*3+n)%participants+i*0x10000000u,((n>>(i%5))&1)||i==1);
        for (U i=0;i<total;++i) {
            auto id=i%3==1 ? 0x100u+(total-i)*7 : i%3==2 ? 0xc0000000u+i:0xff000000u+n;
            ids[i]=s.Create(i,id,i==0?~0u:i==6?0x123u:ids[(i-1)/2],i%5==4?12:2,i+n);
            for (U j=0;j<participants;++j) if (!j || ((i+n+j)%3))
                s.Change(i,(j*5+1)%participants,true);
        }
        s.Inspect(total);
        s.Update(false,true);
        s.Update(false,true);
        s.Update(true,true);
        for (U i=0;i<participants;++i) s.Visible(i,false);
        s.Update(false,true);
        s.Update(true,true);
        s.Update(true,true);
        for (U i=0;i<participants;++i) s.Visible(i,true);
        for (U i=0;i<total;++i) s.Change(i,1,true);
        s.Update(false,true);
        for (U j=0;j<participants;++j) s.Change(0,j,false);
        s.Update(false,true);
        s.Inspect(total);
        // Retire the low local ID while another local ID remains live.
        for (U i=0;i<98;++i) s.Update(false,false);
        Show(s.Create(total,~0u,ids[3],2,n+1));
        s.AssignUnit(total,0);
        s.AssignUnit(total-1,0);
        s.Erase(total-1);
        s.Update(false,true);
        for (U i=1;i+1<total;++i) {
            s.AssignUnit(i,i%participants);
            for (U j=0;j<participants;++j) s.Change(i,j,false);
        }
        s.Update(false,true);
        s.Update(true,true);
        s.End();
        std::putchar('\n');
    }
    return 0;
}
} // namespace commanddb
