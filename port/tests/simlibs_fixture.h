#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace simlibs {
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr char Program[]=R"(
assert(select('#',profile.tick(12,45))==0)
assert(select('#',profile.tick())==0)
assert(not pcall(kore.optimizer,'enable','unknown'))
assert(not pcall(kore.optimizer,nil,'getfield'))
function change(i)
    local mode=({'enable','disable','other','Enable',7,'enable'})[i%6+1]
    local key=({'getfield','cse','cse','getfield','cse'})[i%5+1]
    local function run()
        assert(select('#',kore.optimizer(mode,key))==0)
    end
    if i%4==0 then
        local co=coroutine.create(run)
        assert(coroutine.resume(co))
    elseif i%4==1 then
        kore.optimizer('unused',mode,key)
    else
        run()
    end
end
)";
template<class VM> int Run(int argc,char** argv) {
    VM a,b;
    a.Exec(Program);
    b.Exec(Program);
    std::printf("%u %u\n",a.State(),b.State());
    for (const char* mode:{"enable","disable"}) {
        a.Exec(("kore.optimizer('"+std::string(mode)+"','getfield')").c_str());
        for (auto source:{"return t.a,t['b'],t[4],t[true],t[k]",
                          "return function(t) return t.x, t.y end",
                          "local t=...; return t.key",
                          "f=function(t) return t.x,t.y end g=function(t) return t.name end",
                          "local t={}; function f() return t.name end return t.name.f"}) a.Compile(source);
    }
    a.Exec("kore.optimizer('enable','getfield')");
    int count=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<count;++i) {
        auto& vm=i%7<3?a:b;
        vm.Exec(("change("+std::to_string(i)+")").c_str());
        std::printf("%u %u\n",a.State(),b.State());
    }
    return 0;
}
}
