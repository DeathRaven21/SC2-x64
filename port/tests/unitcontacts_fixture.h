#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <string>

namespace unitcontacts {
using U=std::uint32_t;
constexpr int Count=14;
inline U Bits(float x) { U v; std::memcpy(&v,&x,4); return v; }
inline void Check(bool ok) { if (!ok) std::abort(); }
inline std::string Script() {
    return R"(
result=""
walker={id="u"}
function hit(self,who)
    result=result..self.id..(who and who.id or "-")
    return "ignored",false
end
for i=0,13 do
    local f=hit
    if i==9 then f=false elseif i==10 then f=nil end
    _G["p"..i]={id=string.char(65+i),HandleDestructiveCollision=f}
end
)";
}

struct Box { float x,z,loX,loZ,hiX,hiZ; };
template<class Fixture>
int Run(int argc,char** argv) {
    int n=argc>1 ? std::atoi(argv[1]):256;
    Fixture f;
    for (int k=0;k<n;++k) {
        float x=float((k*997)%179)*.25f,z=float((k*37)%97)*.25f;
        float r=float(k%11)*.375f;
        for (int i=0;i<Count;++i) {
            float dx=float((k+17*i)%19-9)*.5f;
            float dz=float((k+31*i)%21-10)*.5f;
            if (i==0 || i==1 || i==9 || i==10) dx=dz=0;
            if (i==2) { dx=r+.5f; dz=0; }
            if (i==3) { dz=-r-.5f; dx=0; }
            if (i==4) { dz=r+.50025f; dx=0; }
            if (i==5) { dx=-r-.50025f; dz=0; }
            Box b{x+dx,z+dz,x+dx-.5f,z+dz-.5f,x+dx+.5f,z+dz+.5f};
            if (i==13) b={x+80,z+80,x-1,z-1,x+1,z+1};
            f.Add(i,b);
        }
        f.Query(x,z,r,k%3 ? 0x80000000u:0u,true);
        f.Query(x,z,r,~0u,false);
        f.Query(x,z,r,~0u,true);
        f.Direct(k%2);
        for (int i=1;i<Count;i+=2) { Check(f.Remove(i)); Check(!f.Remove(i)); }
        f.Query(x,z,r,1,true);
        for (int i=0;i<Count;i+=2) Check(f.Remove(i));
        f.Query(x,z,r,1,true);
        auto result=f.Result();
        Check(!result.empty());
        std::printf("%s\n",result.c_str());
    }
    return 0;
}
} // namespace unitcontacts
