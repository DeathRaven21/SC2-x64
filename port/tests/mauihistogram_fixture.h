#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char histogramScript[]=R"(
result=''
local c,f=moho.control_methods,moho.histogram_methods
assert(f[1]==c)
g={}
function g:OnInit() emit('i'..c.GetName(self)) end
function g:OnDestroy() emit('d') end
assert(InternalCreateHistogram(g,view)==g)
assert(c.GetParent(g)==view)
local v={-7.9,1.5,'45.5',-0.05,false,1e30,-1e32,'invalid',{}}
assert(f.SetXIncrement(g,v[1+math.mod(index,9)])==g)
assert(f.SetYIncrement(g,v[1+math.mod(index*5+2,9)])==g)
if math.mod(index,7)==1 then assert(f.SetXIncrement(g)==g) end
if math.mod(index,11)==3 then assert(f.SetYIncrement(g,nil)==g) end
)";
inline constexpr char histogramData[]=R"(
local f=moho.histogram_methods
local colors={'0088ff','ff00ff77','Red','blue','DarkSlateGray','badc0g','',123456,false}
local values={}
for j=1,math.mod(index,37) do values[j]=j/(index+1) end
local mt={__index=function(t,k) emit('lookup'..k) end}
local rows={{color=colors[1+math.mod(index,9)],data=values},
            {data={'15.2',true,{},-3.25}},{color='red',data={}},setmetatable({},mt)}
assert(f.SetData(g,rows)==g)
assert(f.SetData(g,{})==g)
assert(f.SetData(g,false)==g)
assert(f.SetData(g)==g)
)";
struct Series {
    U color=0,n=0,bits[16]{};
};
struct Summary {
    U value=0;
    void Add(U u) { value=value*16777619u+u; }
};
template<class Host> int HistogramCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    Host host;
    host.Run(frameSetup);
    host.Open(1);
    host.Run("manual={} probe={1,2,3,4,5}");
    host.Direct();
    U state=0x99b4c0;
    auto next=[&]() { state=state*1664525u+1013904223u;return state; };
    for (U i=0;i<n;++i) {
        char init[64];
        std::snprintf(init,sizeof init,"index=%u",i);
        host.Run(init);
        host.Run(histogramScript);
        host.BindChild();
        Summary digest;
        host.Snapshot(digest);
        U count=1+(next()>>16)%31;
        for (U j=0;j<count;++j) {
            Series data;
            data.color=next();data.n=(next()>>16)%17;
            for (U k=0;k<data.n;++k) data.bits[k]=next();
            if (j%3==1) host.Insert((next()>>16)%j,data);
            else host.Add(data);
            data={};
            host.Snapshot(digest);
        }
        host.Alias(count/2,count-1);
        ++count;
        host.Run(histogramData);
        host.Snapshot(digest);
        auto first=(next()>>16)%count,last=first+(next()>>16)%(count-first+1);
        host.Erase(first,last);
        host.Snapshot(digest);
        host.Draw();
        if (i%2==0) { host.Clear();host.Snapshot(digest); }
        host.Run("moho.control_methods.Destroy(g)");
        host.Update(.125f);
        std::printf("%u %08x %s\n",i,digest.value,host.Result().c_str());
    }
    host.End();
    return 0;
}
} // namespace mauitest
