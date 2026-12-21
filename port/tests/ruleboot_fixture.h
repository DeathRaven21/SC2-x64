#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace ruleboot {
inline void Require(bool condition) { if (!condition) std::abort(); }

// LuaTransfer wire tags. One numeric entry with a shadowdir subtable.
inline std::string Mods(unsigned i) {
    if (!(i%3)) return {};
    if (i%3==1) return "\4\5";
    constexpr char wire[]="\4\0\0\0\200\77\4\1shadowdir\0\1mods/\0\5\5";
    return {wire,sizeof(wire)-1};
}
inline std::string Script(unsigned i) {
    return "assert(type(__active_mods)=='table') "
           "result=GetNonShadowedBlueprintSource('mods/standard/unit.bp') "
           "categories='unfinished' "
           "SpecFootprints{{Name='first',Caps=10,SizeX=2,SizeZ=3},"
           "{Name='name"+std::to_string(i)+"',SizeX=7,SizeZ=4,Caps=10}}";
}
constexpr char finish[]=
    "assert(type(categories)=='table' and categories.FIRST==nil) "
    "old=categories result=result..'/'..tostring(table.getn(__active_mods))";
constexpr char verify[]=
    "assert(old~=categories and categories.FIRST and categories.FIRST~=categories.SECOND) "
    "result=result..'/'..type(categories.SECOND)..'/'..type(categories['units and props']) "
    "assert(not EntityCategoryEmpty(categories.FIRST)) "
    "assert(EntityCategoryEmpty(categories.FIRST-categories.FIRST))";
template<class Driver> int Run(int n) {
    for (int i=0;i<n;++i) {
        Driver d(i);
        d.Exec(finish);
        for (int k=0;k<1+i%11;++k) d.Add("FIRST",k*13+i);
        d.Add("SECOND",24);
        d.Add("units and props",i);
        d.Publish();
        d.Exec(verify);
        d.Event("catalog/init.lua");
        d.Event(i%2 ? "catalog/unit.BP" : "x.bp");
        d.Event("folder/not.bp.lua");
        d.Report();
    }
    return 0;
}
} // namespace ruleboot
