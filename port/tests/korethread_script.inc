#include <cstdio>
#include <cstdlib>
namespace korelua {
static const char* source=R"lua(
local save,load=serialize.tostring,serialize.fromstring
local create,resume,yield=coroutine.create,coroutine.resume,coroutine.yield
__serialize_name_for_object={[_G]='_G',[yield]='yield'}
__serialize_object_for_name={['_G']=_G,yield=yield}
function probe(index)
    local i=tonumber(index)
    local which=i%32
    if which>=20 then
        local function numeric(a,b,s)
            local count,last=0,0
            for v=a,b,s do
                count=count+1
                last=v
                if count==2 then yield(count) end
                if count>=32 then break end
            end
            return count,last
        end
        local bounds={
            {0,1,0.1},{1,0,-0.1},{7,2,-2},{-5,5,3},{'2','4','1'},
            {0,3,0},{1,1,0},{2,1,1},{1,2,-1},{0,2000000000,1},
            {0,1073741824,1},{16777216,16777220,1}
        }
        local t=bounds[which-19]
        local co=create(numeric)
        local ok,x,y=resume(co,t[1],t[2],t[3])
        assert(ok)
        if coroutine.status(co)=='dead' then return save(x,y) end
        assert(x==2)
        local data=save(co)
        local done,n,last=resume(load(data))
        assert(done)
        return data..' / '..save(n,last)
    elseif which==3 then
        local function main(val)
            local v=val+7
            local function inc(n) v=v+n return v end
            local r=yield(inc)
            return v+r
        end
        local thread=create(main)
        local ok,c=resume(thread,i)
        assert(ok and c(1)==i+8)
        local data=save(thread,c)
        local a,f=load(data)
        assert(f(5)==i+13)
        local done,result=resume(a,2)
        assert(done and result==i+15 and f(8)==i+21)
        return data..' / '..save(a,f)
    elseif which==4 then
        local function leaf(x)
            local v=yield(x)
            return v+2
        end
        local function nested(y)
            local r=leaf(y+3)
            return 2*r
        end
        local c=create(nested)
        local ok,v=resume(c,i)
        assert(ok and v==i+3)
        local data=save(c)
        local a=load(data)
        local ok2,w=resume(a,7)
        assert(ok2 and w==18)
        return data..' / '..save(a)
    elseif which==5 then
        local function multi(x)
            local a,b=yield(x,x+3)
            local r=yield(a*b)
            return r+5
        end
        local c=create(multi)
        local ok,v,w=resume(c,i)
        assert(ok and v==i and w==i+3)
        local data=save(c)
        local a=load(data)
        local ok2,t=resume(a,3,4)
        assert(ok2 and t==12)
        return data..' / '..save(a)
    elseif which==6 then
        local function linked()
            local a,b=2,3
            local function pair(n) a=a+n b=b+1 return a*b end
            local m=yield(pair)
            return a+b+m
        end
        local c=create(linked)
        local ok,f=resume(c)
        assert(ok and f(0)==8)
        local data=save(f,c)
        local g,d=load(data)
        assert(g(1)==15)
        local done,v=resume(d,1)
        assert(done and v==9)
        return data..' / '..save(g,d)
    elseif which==7 then
        local function chain(x)
            if x>1 then return chain(x-1) end
            local v=yield(6)
            return v+1
        end
        local co=create(chain)
        local ok,v=resume(co,(i%4)+2)
        assert(ok and v==6)
        local data=save(co)
        local done,w=resume(load(data),i)
        assert(done and w==i+1)
        return data
    elseif which==8 then
        local function collect(a,...)
            local x=yield(a)
            return x,...
        end
        local co=create(collect)
        local ok,r=resume(co,i,3,5)
        assert(ok and r==i)
        local data=save(co)
        local a=load(data)
        local done,x,y,z=resume(a,13)
        assert(done and x==13 and y==3 and z==5)
        return data..' / '..save(a)
    elseif which==9 then
        local function count(n)
            if n>0 then
                local a=count(n-1)
                return n+a
            end
            local v=yield(i)
            return v
        end
        local co=create(count)
        local steps=4+(i%7)*4
        local ok,r=resume(co,steps)
        assert(ok and r==i)
        local data=save(co)
        local done,t=resume(load(data),5)
        assert(done and t==5+steps*(steps+1)/2)
        return data
    elseif which==10 then
        local function read(a,...)
            local t=arg
            local u=yield(a)
            return u,t
        end
        local co=create(read)
        local ok,r=resume(co,i,2,nil,i+1,nil)
        assert(ok and r==i)
        local data=save(co)
        local done,x,t=resume(load(data),6)
        assert(done and x==6)
        return data..' / '..save(t)
    elseif which==11 then
        local function take(a,b,...)
            local x,y,z=...
            local t=yield(x)
            return t,a,b,y,z,...
        end
        local co=create(take)
        local ok,x=resume(co,i,i+1,3,4)
        assert(ok and x==3)
        local data=save(co)
        local done,t,a,b,y,z,p,q=resume(load(data),7)
        assert(done and t==7 and a==i and b==i+1 and y==4 and z==nil and p==3 and q==4)
        return data
    elseif which==12 then
        local function empty(a,...)
            local x=yield(a)
            return x,...
        end
        local co=create(empty)
        local ok,r=resume(co)
        assert(ok and r==nil)
        local data=save(co)
        local done,t,w=resume(load(data),i)
        assert(done and t==i and w==nil)
        return data
    elseif which==13 then
        local function pass(...)
            local v=yield(3)
            return v,...
        end
        local co=create(pass)
        local t={a=i}
        local ok,v=resume(co,t,nil,t,nil)
        assert(ok and v==3)
        local data=save(co,t)
        local a,b=load(data)
        local done,x,w,y,z=resume(a,9)
        assert(done and x==9 and w==b and y==nil and z==b and w.a==i)
        return data
    elseif which==14 then
        local function pass(...)
            local v=yield(3)
            return v,...
        end
        local co=create(pass)
        local ok,v=resume(co,i,nil,i+2,nil)
        assert(ok and v==3)
        local data=save(co)
        local done,x,y,z,w=resume(load(data),9)
        assert(done and x==9 and y==i and z==nil and w==i+2)
        return data
    elseif which==15 then
        local function tail(x) return yield(x) end
        local co=create(tail)
        local ok,x=resume(co,i)
        assert(ok and x==i)
        local data=save(co)
        local done,y,z=resume(load(data),4,8)
        assert(done and y==4 and z==8)
        return data
    elseif which==16 then
        local co
        co=create(function()
            local arg=yield(co)
            return arg==co
        end)
        local ok,x=resume(co)
        assert(ok and x==co)
        local data=save(co,co)
        local c,d=load(data)
        local done,v=resume(c,d)
        assert(done and v and c==d)
        return data
    elseif which==17 then
        local n=i
        local function f()
            local x=yield(n)
            n=n+x
            return n
        end
        local a,b=create(f),create(f)
        local ok,x=resume(a)
        local ok2,y=resume(b)
        assert(ok and ok2 and x==i and y==i)
        local data=save(a,b)
        local c,d=load(data)
        local done,v=resume(c,2)
        local done2,w=resume(d,7)
        assert(done and done2 and v==i+2 and w==i+9)
        return data
    elseif which==18 then
        local function iter(v)
            local sum=v
            for k=1,5 do
                local next=yield(sum)
                sum=sum+next+k
            end
            return sum
        end
        local co=create(iter)
        local ok,v=resume(co,i)
        assert(ok and v==i)
        local data=save(co)
        local a=load(data)
        for j=1,4 do
            local done,w=resume(a,j)
            assert(done and w==i+j*(j+1))
            a=load(save(a))
        end
        local done,w=resume(a,5)
        assert(done and w==i+30)
        return data
    elseif which==19 then
        local function keep(t)
            local j=yield(2)
            return t[j]
        end
        local co=create(keep)
        local tab={co,i}
        local ok,v=resume(co,tab)
        assert(ok and v==2)
        local data=save(tab,co)
        local t,a=load(data)
        local done,w=resume(a,2)
        assert(done and w==i and a==t[1])
        return data
    end
    local function entry(a)
        local v=i+a
        local arg=yield(v)
        return arg+v
    end
    local co=create(entry)
    if i%3>0 then
        local ok,v=resume(co,3)
        assert(ok and v==i+3)
        if i%3>1 then
            local done,r=resume(co,5)
            assert(done and r==i+8)
        end
    end
    local data=save(co,co)
    local a,b=load(data)
    assert(a==b)
    if i%3==0 then
        local ok,v=resume(a,3)
        assert(ok and v==i+3)
    elseif i%3==1 then
        local ok,v=resume(a,5)
        assert(ok and v==i+8)
    else
        assert(coroutine.status(a)=='dead')
    end
    return data..' / '..save(a)
end
)lua";
static int Run(unsigned n) {
    VM vm;
    vm.Run(source);
    for (unsigned i=0;i<n;++i) std::printf("[%u] %s\n",i,vm.Result(i).c_str());
    return 0;
}
} // namespace korelua
