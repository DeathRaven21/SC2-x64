#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>

namespace influence {
using U=std::uint32_t;
using S=std::int16_t;
struct Point { float x,y,z; };
inline U Bits(float x) { U u;std::memcpy(&u,&x,4);return u; }
inline void Show(U x) { std::printf("%x ",x); }
inline void Require(bool ok) { if (!ok) std::abort(); }
struct Scores {
    S *observed,*assigned;
    float* decay;
};
struct Area { int x0,z0,x1,z1; };

template<class Driver> int Cases(U n) {
    Driver::Blank();
    U seed=0x55194613;
    auto next=[&]{ seed=seed*1664525+1013904223;return seed>>3; };
    for (U t=0;t<n;) {
        int width=32+int(next()%205),height=32+int(next()%192);
        int cols=width/32,rows=height/32,count=cols*rows,armies=1+int(next()%6);
        Driver d(width,height,armies);
        for (int i=0;i<count;++i) {
            auto v=d.Center(i);
            Require(v.x==i%cols*32+16 && v.y==0 && v.z==i/cols*32+16);
            Require(d.Index(v)==i);
            for (int a=0;a<armies;++a) {
                auto c=d.ScoresAt(i,a);
                for (int j=0;j<10;++j) {
                    Require(!c.observed[j] && !c.assigned[j] && !c.decay[j]);
                    c.observed[j]=S(next());
                    c.assigned[j]=S(next());
                    c.decay[j]=float(int(next()%93000)-8000)*0.5f;
                }
            }
        }
        for (U trial=0;trial<64 && t<n;++trial,++t) {
            int x0=next()%width,z0=next()%height;
            d.Restrict({x0,z0,x0+1+int(next()%(width-x0)),z0+1+int(next()%(height-z0))});
            Point point{(int(next()%(width*4))-width)*.5f,11.f,(int(next()%(height*4))-height)*.5f};
            if (t%13==1) point={31.875f,0,32.f};
            if (t%13==2) point={32.f,0,64.f};
            int index=d.Index(point),target=next()%armies;
            Require(index>=0 && index<count);
            int army=t%3==0 ? -1-int(t%2):target;
            int type=int(t%14)-1;
            int radius=int(next()%8)-1;
            bool limit=t&1;
            static constexpr float rates[]{-1,0,.01f,.25f,1,1.5f,30,.001f};
            d.Assign(target,point,type,S(next()),rates[(t/14)%8]);
            Show(index);
            Show(d.Get(index,type,army));
            if (trial%7==0) d.Recalculate(index);
            if (trial%4!=0) d.Decay(index);
            auto c=d.ScoresAt(index,target);
            for (int j=0;j<10;++j) {
                Show(std::uint16_t(c.assigned[j]));
                Show(Bits(c.decay[j]));
            }
            Show(d.Get(index,type,army));
            auto value=d.Query(point,index,radius,limit,type,army);
            Show(value);
            std::putchar('\n');
        }
    }
    return 0;
}
} // namespace influence
