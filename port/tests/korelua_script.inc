#include <cstdio>
#include <cstdlib>
#include <string>
namespace korelua {
static const char* source=R"lua(
local save,load=serialize.tostring,serialize.fromstring
local named={__index=function() error('index') end,__newindex=function() error('newindex') end}
__serialize_name_for_object = {[named]='meta',[math.abs]='math.abs'}
__serialize_object_for_name = {meta=named,['math.abs']=math.abs}
local function cycle(...)
    local data=save(...)
    local restored=save(load(data))
    return data .. ' / ' .. restored
end
function probe(i)
    i=tonumber(i)
    if i==20 then
        local m=getmetatable({})
        local p=m and getmetatable(m)
        return type(m)..' '..type(p)..' '..tostring(m==getmetatable({}))..' '..tostring(p==m)..' '..tostring(p and p==getmetatable(p))
    end
    local which=i%20
    local f=(i-53)*0.25
    local s='s'..i..'\000a\t\n"\\'..string.rep('m',i%47)
    if which==0 then return cycle() end
    if which==1 then return cycle(f,i%2==1,s,s,'',nil,55) end
    if which==2 then return cycle(named,math.abs,named,true) end
    local t={}
    if which==3 then return cycle(t,t) end
    if which==4 then return cycle({s,f,false},f) end
    if which==5 then
        local child={t}
        t[1],t[2]=child,child
        setmetatable(t,named)
        local data=save(t,child,t)
        local a,b,c=load(data)
        assert(a==c and a[1]==b and b[1]==a and a[2]==b and getmetatable(a)==named)
        return data .. ' / ' .. save(a,b,c)
    end
    if which==6 then return cycle({x=f}) end
    if which==7 then return cycle({a=s,b=3,c=false},s) end
    if which==8 then t[s]=t return cycle(t) end
    if which==9 then return cycle({1,2,3,4,5,x=2,y=3,z=s}) end
    if which==10 then
        for k=1,i%31 do t[k]=k-f end
        return cycle(t)
    end
    if which==11 then
        t[s]=7
        t[false]=false
        t[42]=f
        t[5]=s
        return cycle(t)
    end
    if which==12 then return cycle(t,{},{t}) end
    if which==13 then return cycle(setmetatable(t,nil),t) end
    if which==14 then
        local iter=pairs(t)
        local iiter=ipairs(t)
        __serialize_object_for_name['_G.__kore_intern_next']=iter
        __serialize_object_for_name['_G.__kore_intern_inext']=iiter
        return cycle(iter,iiter,iter)
    end
    if which==15 then return cycle(setmetatable(t,{abc=true}),false) end
    for k=1,1+i%29 do
        local n=(k*125+i*7)%113
        if which==16 then t['a'..n]=k
        elseif which==17 then t[n-51.25]=k
        elseif which==18 then t[n]=n
        else
            t[k]=k
            t['k'..n]=n
            t[n-13.5]=i
        end
    end
    return cycle(t)
end
)lua";

static int Run(unsigned count) {
    VM vm;
    vm.Run(source);
    for (unsigned i=0;i<count;++i) {
        std::printf("[%u] %s\n",i,vm.Result(i).c_str());
    }
    return 0;
}
} // namespace korelua
