#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace gamelibs {
constexpr char program[]=R"(
function check(n)
    local r={}
    local function emit(x) table.insert(r,tostring(x)) end
    local a=((n%2==0) and -1 or 1)*(n*1237+n%9*.25)
    local b=(n*11)%66
    if n%7==0 then a=tostring(a) end
    if n%11==0 then a=2^31 end
    if n%13==0 then a=-1 end
    if n%19==0 then a=0 end
    emit(bitlib.band(a,b))
    emit(bitlib.bor(a,b))
    emit(bitlib.bxor(a,b))
    emit(bitlib.lshift(a,b))
    emit(bitlib.rshift(a,b))
    emit(bitlib.bor('0x04',3.5))
    local special={0,0.1,-1.6,1.9,-2^31,2^31,2^32,2^32+512,2^45,2^64}
    local input=special[1+n%10]
    emit(bitlib.bor(input,3))
    emit(bitlib.rshift(input,b))
    local t=table.create(n%9,(n*7)%9)
    local meta={tag=n}
    setmetatable(t,meta)
    emit(table.empty(t))
    t[1]=n
    t.item=41
    t[(n%7)+2]=false
    local src=table.create(0,0)
    for j=1,n%12 do
        if j%3==0 then src['s'..j]=false else src[2*j]=j end
    end
    if n%17==0 then src=t end
    emit(table.empty(src))
    table.resizeandclear(t,src)
    emit(t.item)
    emit(table.empty(t))
    for j=1,9 do emit(t[j]) end
    table.clear(t)
    emit(table.empty(t))
    emit(rawget(t,'item'))
    emit(getmetatable(t)==meta)
    t[1]=false
    emit(table.empty(t))
    t[1]=nil
    t.x=false
    emit(table.empty(t))
    t.x=nil
    emit(table.empty(t))
    for j=1,15 do t['k'..j]=j end
    table.clear(t)
    t[3]=n
    for j=1,15 do t['k'..j]=j*3 end
    local count,total=0,0
    for k,v in pairs(t) do count=count+1 total=total+v end
    emit(count)
    emit(total)
    local f={bitlib.band,bitlib.bor,bitlib.bxor,bitlib.lshift,bitlib.rshift}
    for i=1,5 do
        emit(pcall(f[i],1))
        emit(pcall(f[i],1,2,3))
        emit(pcall(f[i],{},0))
        emit(pcall(f[i],2,-1))
    end
    emit(pcall(table.empty,1))
    emit(pcall(table.resizeandclear,t,1))
    emit(pcall(table.clear,false))
    emit(pcall(table.create,1))
    local hole=table.create(0,0)
    table.clear(hole)
    emit(table.empty(hole))
    hole.x=1
    table.clear(hole)
    emit(table.empty(hole))
    local tag={}
    debug.setmetatable(hole,tag)
    emit(getmetatable(hole)==tag)
    emit(debug.getinfo(1,'S').source)
    -- A tied score determines which strategy gets the next random draw.
    -- Check the comparator call sequence as well as the order of equal keys.
    local len=n%64
    local scores={}
    local order={}
    local trace={}
    for i=1,len do
        order[i]=i
        scores[i]=(i*i*(n+3)+i*17+n)%(1+math.floor(n/64))
    end
    if n==7 then scores={38,35,36,47,47,27,7} end
    table.sort(order,function(x,y)
        table.insert(trace,x..'/'..y)
        return scores[x]>scores[y]
    end)
    emit(table.concat(order,','))
    emit(table.concat(trace,','))
    table.sort(scores)
    emit(table.concat(scores,','))
    result=table.concat(r,' ')
end
)";

template<class T> int Run(int argc,char** argv) {
    T test;
    int n=argc>1?std::atoi(argv[1]):2048;
    test.Eval(program);
    for (int i=0;i<n;++i) {
        test.Eval(("check("+std::to_string(i)+")").c_str());
        std::puts(test.Result().c_str());
    }
    return 0;
}
} // namespace gamelibs
