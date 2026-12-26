#include <cstdlib>
#include <cstdio>

namespace korelua {
static const char* source=R"lua(
local save,load=serialize.tostring,serialize.fromstring
local y=coroutine.yield
local p,ip,kp=pairs({}),ipairs({}),kpairs({})
-- The game's saveload.lua names the global C functions. They are
-- different closures from the generators returned by the pair helpers.
local a,b,c=__kore_intern_next,__kore_intern_inext,__kore_next_placeholder
assert(type(a)=='function' and type(b)=='function' and type(c)=='function')
assert(a~=p and a~=next and b~=ip and c~=kp)
local key,value=a({17},nil)
assert(key==1 and value==17)
key,value=b({18},0)
assert(key==1 and value==18)
__serialize_name_for_object={[_G]='_G',[y]='yield'}
__serialize_object_for_name={_G=_G,yield=y}
for name,f in _G do
    if type(name)=='string' and string.sub(name,1,7)=='__kore_' then
        __serialize_name_for_object[f]='_G.'..name
        __serialize_object_for_name['_G.'..name]=f
    end
end
local function count(...) return arg.n end
assert(count(c({19},false))==0)
function probe(id)
    local i=tonumber(id)
    local which=i%16
    local t={i,i+1,i+2,i+3}
    if which==0 then
        local f,s,v=kpairs(t)
        assert(f==kp and s==t)
        return type(v)..' '..tostring(v)..' '..count(f(s,v))..' '..save(f,s,v)
    end
    if which==1 then
        local f,s,v=pairs(t)
        local g,b,x=ipairs(t)
        local k,w=f(t,nil)
        local j,z=g(t,1)
        return count(f(t,4))..' '..count(g(t,4))..' '..count(next(t,4))..' '..save(k,w,f,g,j,z)
    end
    if which<8 then
        if which==2 then t={} end
        if which==3 then t[1]=nil t[3]=nil end
        if which==4 then t={a=i,b=i+1,c=i+2} end
        if which==5 then t.key=i t.other=3 end
        if which==6 then for j=1,i%13+1 do t['x'..j]=j end end
        if which==7 then t={false,false,true} end
        local text=''
        for k,v in kpairs(t) do
            text=text..tostring(k)..'='..tostring(v)..','
        end
        return text..' '..save(t)
    end
    local function run(x)
        local sum=0
        if which==8 or which==12 then
            for k,v in x do
                sum=sum+v
                if k==2 then y(sum) end
            end
        elseif which==9 or which==13 then
            for k,v in pairs(x) do
                sum=sum+v
                if k==2 then y(sum) end
            end
        elseif which==10 or which==14 then
            for k,v in ipairs(x) do
                sum=sum+v
                if k==2 then y(sum) end
            end
        else
            for k,v in kpairs(x) do
                sum=sum+v
                if k==2 then y(sum) end
            end
        end
        return sum
    end
    if which>11 then t[5]=i+4 end
    local old=next
    if which==8 or which==12 then next=function() error('global next') end end
    local co=coroutine.create(run)
    local ok,s=coroutine.resume(co,t)
    assert(ok and s==2*i+1)
    local text=save(co)
    local a=load(text)
    local done,r=coroutine.resume(a)
    local expect=4*i+6
    if which>11 then expect=expect+i+4 end
    assert(done and r==expect)
    next=old
    return text..' / '..save(r)
end

-- Reusing a slot after collection can change the order of additions made
-- by a simulation script. Sweep between changes, including empty slots.
local modes={'','v','k','kv'}
local function slots(i)
    local mode=modes[i%4+1]
    local flags={__mode=mode}
    local seen=setmetatable({}, {__mode='v'})
    local t=setmetatable({},flags)
    do
        local key, value={}, {}
        seen[1],seen[2]=key,value
        t[key]=value
        if i%8<4 then t[key]=nil end
    end
    for n=1,3 do collectgarbage('collect') end
    local held=(seen[1] and '1' or '0')..(seen[2] and '1' or '0')
    for j=1,8 do t['extra'..j]=true end
    collectgarbage('collect')
    local after=(seen[1] and '1' or '0')..(seen[2] and '1' or '0')
    local a=setmetatable({},flags)
    local seed=i%65521
    local function draw(n)
        seed=(seed*129+19)%65521
        return seed%n+1
    end
    for j=1,48 do
        local id=draw(8)
        local name='slot'..id
        if j==26 or j==44 then collectgarbage('collect') end
        if draw(5)<3 then a[name]=nil else a[name]=id end
    end
    local order={}
    for k,v in pairs(a) do table.insert(order,v) end
    return held..after..' '..table.concat(order,',')
end
local iter=probe
function probe(id)
    return iter(id)..' / slots '..slots(tonumber(id))
end
)lua";
static int Run(int argc,char** argv) {
    unsigned count=argc>1 ? unsigned(std::atoi(argv[1])) : 1024;
    VM vm;
    vm.Run(source);
    for (unsigned i=0;i<count;++i) std::printf("[%u] %s\n",i,vm.Result(i).c_str());
    return 0;
}
} // namespace korelua
