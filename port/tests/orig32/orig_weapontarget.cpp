#include "entity_category.h"
#include "height_map.h"
#include "unit_runtime.h"
#include "unit_weapon.h"
#include "../weapontarget_fixture.h"

namespace weapontarget {
using bvser32::Word;
using category32::Category;
inline B& Byte(U p) { return *reinterpret_cast<B*>(p); }
struct Rules {
    U methods[51]{};
    U vt=P(methods);
    Category structures{};
    static U __thiscall Lookup(void* ptr,const char* name) {
        ValidateName(name);
        return P(ptr)+4;
    }
    Rules() { methods[50]=P(reinterpret_cast<void*>(Lookup)); }
};
static U __cdecl Simulation(U p) { return p; }
struct Grid {
    std::uint16_t w=size,h=size;
    U unused=0,origin=0;
    B* samples=data;
    B data[size*size]{};
};
struct Original {
    terrain32::Map heights{size,size};
    U map[0x1540/4]{P(&heights)},sim[0x940/4]{},lua[8]{};
    Grid region,cost;
    U regionPtr=P(&region),costPtr=P(&cost);
    U holders[2][layers]{},catalog[5]{},owner=P(catalog);
    Rules rules;
    U body[0x300/4]{},bp[0x3c0/4]{},blip[0x400/4]{};
    unit32::Unit shooter,victim;
    unit32::Entity entity;
    weaponunit32::Weapon weapon;
    U w=weapon.Obj(),b=P(blip),layerMap=P(bp)+0x1dc+0xac;
    Category& disallow=*reinterpret_cast<Category*>(w+0x110);
    Category& only=*reinterpret_cast<Category*>(w+0x138);
    float point[3]{};
    Original() {
        std::fill_n(heights.Data(),(size+1)*(size+1),512);
        Word(0x18ca52c)=P(sim);
        Word(P(sim)+0x8d0)=P(map);Word(P(sim)+0x92c)=P(&owner);
        Word(P(sim)+0x8cc)=P(&rules.vt);Word(P(sim)+0x8dc)=P(lua);lua[7]=P(sim);
        for (U i=0;i<2;++i) {
            catalog[i*2+1]=P(holders[i]);catalog[i*2+2]=P(holders[i]+layers);
            for (U j=0;j<layers;++j) holders[i][j]=i?P(&costPtr):P(&regionPtr);
        }
        Word(w+0x44)=P(sim);Word(w+0x48)=P(bp);Word(w+0x54)=shooter.Obj();
        Word(shooter.Obj()+0x1ac)=P(sim);Word(b)=0x136715c;
        Call(0x5aa410,{0,0,0,0,layerMap});
    }
    void Restrict(U key,U member) {
        auto& item=*reinterpret_cast<Category*>(Call(0x5aa440,{0,0,P(&key),0,0,layerMap}));
        item.Add(member);
    }
    void Prepare(const Sample& d) {
        std::fill_n(region.data,size*size,d.region);
        std::fill_n(cost.data,size*size,d.cost);
        Word(P(map)+0x1534)=d.wet;std::memcpy(map+0x1538/4,&d.level,4);
        Word(P(body)+0x5c)=d.ordinal;
        point[0]=d.x;point[1]=d.y;point[2]=d.z;
        for (U e:{entity.Obj(),victim.Entity(),b}) {
            std::memcpy(reinterpret_cast<void*>(e+0xa8),point,12);
            Word(e+0x14c)=d.layer;Word(e+0x1a4)=P(sim);
            Word(e+0x194)=d.missing ? 0 : P(body);
        }
        Byte(w+0x10c)=d.active;Word(w+0x7c)=d.flags;
        Byte(P(bp)+0x121)=d.above;Byte(P(bp)+0x127)=d.below;
        Byte(P(bp)+0x128)=d.noGround;Byte(P(bp)+0x12c)=d.ignore;
        Word(P(bp)+0x84)=d.path;
        rules.structures.Init();disallow.Init();only.Init();
        if (d.structure) rules.structures.Add(d.ordinal);
        if (d.deny<2) disallow.Add(d.ordinal+d.deny);
        if (d.only<2) only.Add(d.ordinal+d.only);
        if (d.rule<3) Restrict(127,d.ordinal);
        if (d.rule==1 || d.rule==3) Restrict(d.layer,d.ordinal+1);
        if (d.rule==2) Restrict(d.layer,d.ordinal);
    }
    void Test(int kind) {
        if (kind==4) Call(0x630860,{b+0x2cc,0,0,0,victim.Obj()});
        U e[]={0,entity.Obj(),victim.Entity(),b,b};
        Note(Call(0x7de820,{0,0,0,0,0,e[kind]},{w})&255);
        U t[8]{};
        std::memcpy(t+3,point,12);
        Call(0x664000,{P(t+1),e[kind]});
        for (int n:{0,1,2,3,-1}) {
            t[0]=U(n);Note(Call(0x7deab0,{0,P(t)},{w})&255);
        }
        Call(0x664000,{P(t+1),0});
        Call(0x630860,{b+0x2cc,0,0,0,0});
    }
    void End() {
        rules.structures.Reset();disallow.Reset();only.Reset();
        Call(0x5aa580,{layerMap});
    }
    ~Original() {
        Call(0x5a7c20,{layerMap});
        Word(0x18ca52c)=0;
    }
};
} // namespace weapontarget
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0xecd710,reinterpret_cast<void*>(weapontarget::Simulation));
    int rc=weapontarget::Cases<weapontarget::Original>(argc,argv);
    Call(0x10bf0d0);Call(0x10bf0f0);
    return rc;
}
