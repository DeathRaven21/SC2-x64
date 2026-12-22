#pragma once
#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace userfog {
using U=unsigned;
using Image=std::vector<unsigned char>;
inline void Check(bool ok) { if (!ok) std::abort(); }

struct Trial {
    U n,width,height,pitch,focus,mask;
    int rect[4];
    explicit Trial(U i):n(i%17),width(8+8*(i/17%7)),height(8+2*(i/3%11)),
        pitch(width/2+i%5),focus(i%13==0 ? ~0u : i%16),mask(i*0x25d15bdu) {
        if (i%7==1) mask=0;
        if (i%7==2) mask=~0u;
        rect[0]=int((i/4)%(width/4));
        rect[1]=int((i/6)%(height/4));
        rect[2]=int(width/2-i%3);
        rect[3]=int(height/2-i%4);
        if (!(i%9)) rect[2]=rect[0];
        if (!(i%11)) rect[3]=rect[1];
    }
    void Bounds(U i,int (&r)[4]) const {
        int w=int(pitch),h=int(height/2);
        switch (i%7) {
        case 0: r[0]=0;r[1]=0;r[2]=w;r[3]=h; break;
        case 1: r[0]=-1;r[1]=-2;r[2]=w+2;r[3]=h+2; break;
        case 2: r[0]=0;r[1]=1;r[2]=w;r[3]=h-1; break;
        case 3: r[0]=1;r[1]=0;r[2]=w-1;r[3]=h; break;
        case 4: r[0]=w/2;r[1]=1;r[2]=w/2;r[3]=h; break;
        case 5: r[0]=0;r[1]=h;r[2]=w;r[3]=h; break;
        default: for (U j=0;j<4;++j) r[j]=rect[j]; break;
        }
    }
    U Allies(U army) const { return (mask>>army)&1 && focus!=~0u ? 1u<<focus : 0; }
    int Cell(U army,U i) const {
        U x=mask+army*2633u+3767u*i;
        x^=x>>11;
        return !(x&7)?0:(x&7)==1?-1:(x&7)==2?2:0;
    }
};
template<class Runner> int Run(int argc,char** argv) {
    U trials=argc>1 ? U(std::atoi(argv[1])) : 1024;
    Runner::Start();
    for (U i=0;i<trials;++i) {
        Trial q(i);
        Runner runner(q);
        auto c=std::string("ren_FogIntensity ")+std::to_string(int((i*177u)%713)-240);
        std::printf("%u %d ",i,runner.Set(c.c_str()));
        Image image(q.pitch*(q.height/2)+16,0x89);
        runner.Write(q,image);
        for (auto value:image) std::printf("%02x",U(value));
        int area[4];
        auto mask=q;
        if (i%17==8) mask.pitch=1;
        if (i%19==7) mask.height=2;
        mask.Bounds(i,area);
        if (mask.pitch==1) {
            area[0]=0;
            area[2]=1;
        }
        runner.Mask(mask,area,image);
        std::putchar(' ');
        for (auto value:image) std::printf("%02x",U(value));
        std::printf(" %u",runner.Gather(q));
        for (U k=0;k<22 && q.n;++k) {
            U index=(i+7*k)%(runner.Size()+1);
            U id=(k+11*i)%q.n;
            runner.Insert(index,id);
            std::printf(" %u",runner.Capacity());
        }
        std::printf(" %u ",runner.Size());
        for (U j=0;j<runner.Size();++j) std::printf("%x",runner.At(j));
        std::putchar('\n');
    }
    Runner::Stop();
    return 0;
}
} // namespace userfog
