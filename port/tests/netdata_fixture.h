#pragma once
#include "neural_fixture.h"
#include <string>

namespace neural {
constexpr const char* init=R"lua(
brain={} other={}
setmetatable(brain,{__index=moho.aibrain_methods})
local step,calls
local function row(n,bias)
    local a={}
    for j=1,n+1 do a[j]=(step+bias-j*3)*.125 end
    if n>2 then a[2]="0.375" end
    return a
end
local function network(n,h,o)
    return {NumInputNodes=n+.75,NumHiddenNodes=tostring(h),NumOutputNodes=o,
        InputWeights=row(n*h,4),InputBiasWeights=row(h,-3),
        HiddenWeights=row(h*o,1),HiddenBiasWeights=row(o,6)}
end
local values
function import(name)
    assert(name=="/lua/ai/skirmish/NeuralNetData.lua")
    calls=calls+1
    if step%7==0 then return nil end
    if step%7==3 and calls>1 then return {} end
    if step%7==4 and calls>1 then return nil end
    return values
end
function exercise(i)
    step=i
    calls=0
    values={
        [3]=network(1,1,1),
        NotANet={NumOutputNodes=8}, number=3, text="noise",
        Zulu=network(2,3,2),
        Alpha=network(1,2,i%5==0 and 3 or 2),
        ANameWithMoreThan15=network(i%5==2 and 3 or 2,1,1),
    }
    assert(select("#",brain:LoadNetData())==0)
    assert(select("#",brain:DumpNetData())==0)
    result=tostring(calls)
end
)lua";
inline U step;
inline const char* Resolve(const char* key) {
    Check(!std::strcmp(key,"/lua/ai/skirmish/NeuralNetData.lua"));
    std::puts("resolve");
    return step%5==2 ? "":"memory";
}
inline bool Begin(const char* path) {
    Check(!std::strcmp(path,"memory"));
    std::puts("open");
    return step%5!=3;
}
inline void Finish() { std::puts("close"); }
template<class Trial> int DataCases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):128;
    Trial t;
    for (step=0;step<n;++step) {
        std::printf("case %u\n",step);
        std::string result=t.Script("exercise("+std::to_string(step)+")");
        std::printf("imports %s\n",result.c_str());
        t.CheckState();
    }
    return 0;
}
} // namespace neural
