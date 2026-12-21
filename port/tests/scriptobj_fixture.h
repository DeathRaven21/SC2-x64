#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace scriptobj {
using U=unsigned;
inline void Check(bool condition) { if (!condition) std::abort(); }
inline constexpr const char* setup=R"lua(
local methods = { marker="plain" }
function methods:Echo(...)
    return self.marker, tostring(select('#',...)), ...
end
function methods:Empty() end
function methods:Fail() error("bad call") end
methods.MissingValue = "string"
function methods:Drop() DropNative() return IsDestroyed(self) and "deleted" or "alive" end
Plain = setmetatable({__index=methods},{})
Called = setmetatable({}, {__call=function(cls,...)
    local s=cls==Called and "called" or "bad"
    for i=1,select('#',...) do s=s..":"..tostring(select(i,...)) end
    return setmetatable({marker=s},Plain)
end})
Throws = setmetatable({}, {__call=function() error("bad ctor") end})
Nothing = setmetatable({}, {__call=function() return nil end})
Instance = setmetatable({marker="direct"},Plain)
A,B,C,D,E="alpha",nil,"gamma","delta","epsilon"
False,Number=false,7
function Status()
    return (IsDestroyed(current) and "gone" or "live") .. "/" ..
           (IsDestroyed(current._c_object) and "gone" or "live") .. "/" ..
           (IsDestroyed(nil) and "gone" or "live") .. "/" ..
           (IsDestroyed({}) and "gone" or "live") .. "/" ..
           (IsDestroyed({_c_object="x"}) and "gone" or "live")
end
)lua";

inline constexpr const char* keys[]{"A","B","C","D","E"};

template<class VM> int Run(int count) {
    for (int i=0;i<count;++i) {
        VM vm;
        unsigned n=unsigned(i);
        const char* kind=(!n || n%4==0) ? "Plain" : "Called";
        if (n) {
            if (n%19==0) kind="False";
            else if (n%23==0) kind="B";
            else if (n%29==0) kind="A";
            else if (n%31==0) kind="Number";
        }
        vm.Begin(n,kind);
        std::printf("%u/%d/%d ",n,vm.Count(),vm.Top());
        vm.Status();
        vm.Get("marker");
        vm.Get("absent");
        vm.Execute("Echo",n%6,n%9==1);
        vm.Execute("Fail",2,false);
        vm.Execute("Missing",1,false);
        vm.Execute("MissingValue",0,false);
        vm.Execute("Empty",5,false);
        vm.Execute("Echo",5,false);
        if (n%3==1) vm.Execute("Drop",3,false);
        vm.End(n);
        vm.Status();
        std::printf("%d/%d\n",vm.Count(),vm.Top());
    }
    return 0;
}
} // namespace scriptobj
