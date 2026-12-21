#pragma once
#include "float_fixture.h"
#include <array>

namespace buildoverlay {
using U=std::uint32_t;
using floats::Bits;
struct Point { float x,y,z; };
struct Blueprint {
    U width,depth;
    float x,z,skirtWidth,skirtDepth,limit;
};
struct Sample {
    Blueprint bp[2];
    Point point[7];
    float pixel[4],projection[16],view[16];
    bool water;
    float level,minimum;
    U count,changeType,move,color;
};
struct Terrain {
    std::array<std::uint16_t,257*257> data;
    Terrain() {
        for (unsigned i=0;i<data.size();++i) {
            int x=i%257,z=i/257;
            data[i]=std::uint16_t((x*(7+z%16)+z*13)%4096);
        }
    }
};
constexpr U ids[]={9,4,27,5,8,17,1};

template<class Check>
int Run(int argc,char** argv,Check check) {
    unsigned count=argc>1?std::atoi(argv[1]):512;
    floats::Random r{0xb3397};
    for (unsigned i=0;i<count;++i) {
        Sample s{};
        s.count=i%7;s.changeType=r.Next();s.move=r.Next();s.color=r.Next()|0xa0000000;
        s.minimum=(r.Next()%8+1)*.375f;
        s.water=(i&1)!=0;s.level=float(r.Next()%500)*.03125f;
        for (auto& p:s.bp) {
            p.width=r.Next()%10+1;p.depth=r.Next()%10+1;
            p.x=int(r.Next()%13)*.0625f-.5f;p.z=int(r.Next()%8)*.125f-.25f;
            p.skirtWidth=(r.Next()&1)?(r.Next()%45+1)*.125f:0;
            p.skirtDepth=(r.Next()&1)?(r.Next()%59+1)*.125f:0;
            p.limit=(r.Next()%91+1)*.125f;
        }
        for (auto& p:s.point)
            p={20.f+(r.Next()%3400)*.0625f,(r.Next()%1000)*.015625f,20.f+(r.Next()%3400)*.0625f};
        if (i%8==0) s.point[0]={54.5f,4,79.5f};
        for (int j=0;j<3;++j) s.pixel[j]=(int(r.Next()%99)-30)*.00001f;
        s.pixel[3]=.003f+float(r.Next()%400)*.0005f;
        s.projection[0]=1;s.projection[5]=1.75f;s.projection[10]=-1;s.projection[11]=-1;
        s.projection[14]=-float(i%32+1);
        s.view[0]=s.view[5]=s.view[10]=s.view[15]=1;
        s.view[12]=s.point[0].x;s.view[13]=s.point[1].y;s.view[14]=s.point[2].z;
        std::printf("%u ",i);
        check(s);
        std::putchar('\n');
    }
    return 0;
}
} // namespace buildoverlay
