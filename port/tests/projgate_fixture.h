#pragma once
#include "float_fixture.h"
#include <string>

namespace projgate {
using U=std::uint32_t;
using floats::Bits;
inline void Show(U i) { std::printf(" %08x",i); }
#define Check(b) do { if (!(b)) { std::fprintf(stderr,"projgate at %d: %s\n",__LINE__,#b);std::abort(); } } while(false)
inline constexpr const char* names[]{"TORPEDO","MISSILE","DIRECTFIRE","ANTIMISSILE","STRATEGIC","EMP"};
inline int Category(const char* name) {
    for (int i=0;i<6;++i) if (!std::strcmp(name,names[i])) { std::putchar('a'+i);return i; }
    std::abort();
}
inline constexpr char setup[]=R"(
projectile={}
target={}
local function reflected(self)
    result=result..(self==projectile and 'h' or 'x')
    if mode==2 then return true end
    if mode==3 then return 0 end
end
local function reflect(self,shot)
    result=result..(self==target and shot==projectile and 'r' or 'x')
end
local function collide(self,shot)
    result=result..(self==target and shot==projectile and 'c' or 'x')
    if mode==2 then return 0 end
    if mode==3 then return false end
    if mode==4 then return 'yes' end
end
function begin(m)
    mode=m
    result=''
    projectile.HasReflected=reflected
    if m==4 then projectile.HasReflected=false end
    if m==0 then projectile.HasReflected=nil end
    target.OnReflectProjectile=reflect
    target.OnProjectileCollisionCheck=collide
    if m==0 then target.OnProjectileCollisionCheck=nil end
    if m==1 then target.OnProjectileCollisionCheck=false end
end
)";
struct Case {
    U seed,from,to,target,mask[2],kind;
    bool friendly,allowed,ally,tracking,must,locked,shield;
    float chance;
    std::string script;
    explicit Case(U i) {
        floats::Random random{i+0x78cfd0};
        seed=random.Next();
        kind=i%9;
        target=random.Next()%4;
        from=random.Next()%4;
        to=random.Next()%3;
        locked=random.Next()&1;tracking=random.Next()&1;must=random.Next()&1;
        allowed=random.Next()&1;ally=random.Next()&1;friendly=random.Next()&1;
        shield=(random.Next()%7)!=0;
        mask[0]=random.Next()&63;mask[1]=random.Next()&63;
        if (kind==3 && i%4) mask[0]&=15;
        chance=float(int(random.Next()%7)-1)*.25f;
        script="begin("+std::to_string(random.Next()%5)+")";
    }
};
template<class World> int Cases(int argc,char** argv) {
    World world;
    U n=argc>1?U(std::atoi(argv[1])):8192;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        world.Step(Case(i));
        std::putchar('\n');
    }
    return 0;
}
} // namespace projgate