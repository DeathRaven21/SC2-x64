#pragma once
#include "float_fixture.h"
#include <string>

namespace entityclass {
using U=std::uint32_t;
#define Check(ok) do { if (!(ok)) { std::fprintf(stderr,"entityclass line %d: %s\n",__LINE__,#ok);std::abort(); } } while (false)
inline constexpr char setup[]=R"(
function note(x) result=result..x..';' end
local function make(name)
    local cls={}
    cls.__index=cls
    function cls:Probe() note('probe-'..name) end
    return setmetatable(cls,{__call=function(proto,...)
        note('new-'..name..'-'..select('#',...))
        return setmetatable({},proto)
    end})
end
local unit,projectile,prop,normal,custom=make('U'),make('J'),make('P'),make('D'),make('C')
function import(path)
    note('import-'..path)
    if string.sub(path,1,9)=='/lua/sim/' then
        if mode==5 then return {} end
        if mode==6 then return false end
        return {Unit=unit,Projectile=projectile,Prop=prop}
    end
    if mode==2 then return nil end
    if mode==3 then return {} end
    if mode==7 then return setmetatable({},{__index={Custom=custom,TypeClass=normal}}) end
    if mode==8 then return 'not a table' end
    if mode==9 then return {Custom=false,TypeClass=false} end
    return {Custom=custom,TypeClass=normal}
end
)";
inline U mode=0;
struct Sample {
    U kind;
    const char *name,*source,*path,*cls;
    explicit Sample(U index) : kind(index%4) {
        mode=(index/4)%10;
        name=index%5?"projectile":"long-blueprint-identifier-for-class";
        constexpr const char* sources[]{"/units/unit_1/unit_1_unit.bp","/projectiles/shot_proj.bp",
             "/props/one.bp","/dir_name/item.bp","units/name_unit.bp","/folder/test_a_b.bp"};
        source=sources[(index/40)%6];
        path=(index/240)%2?"/explicit/class.lua":"";
        cls=(index/4+index/40+index/240)%2?"Custom":"";
    }
    std::string Start() const { return "result='' mode="+std::to_string(mode); }
};
inline bool Info(const char* path) {
    std::printf("<%s>",path);
    if (!std::strncmp(path,"/lua/sim/",9)) return mode!=4;
    return mode!=1 && mode!=4 && mode!=5 && mode!=6;
}
inline void Warning(const char* text) { std::printf("(%s)",text); }
template<class T> int Cases(int argc,char** argv) {
    T world;
    U n=argc>1?U(std::atoi(argv[1])):480;
    for (U i=0;i<n;++i) {
        world.Run(Sample(i));
        std::putchar('\n');
    }
    return 0;
}
} // namespace entityclass
