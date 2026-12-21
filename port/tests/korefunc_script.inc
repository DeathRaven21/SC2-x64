#include <cstdio>
#include <cstdlib>
namespace korelua {
static const char* source=R"lua(
local save,load=serialize.tostring,serialize.fromstring
__serialize_name_for_object = {[_G]='_G'}
__serialize_object_for_name = {['_G']=_G}
function probe(index)
    local i=tonumber(index)
    local count=i
    local function add(step)
        count=count+step
        return count
    end
    local function get() return count end
    if i%8==1 then
        local function outer(a)
            return function(b) return a+b+count end
        end
        local left,right=outer(3),outer(7)
        local data=save(left,right,outer)
        local a,b,c=load(data)
        assert(a(1)==i+4 and b(2)==i+9 and c(11)(3)==i+14)
        return data..' / '..save(a,b,c)
    elseif i%8==2 then
        local function fact(x)
            if x<=1 then return 1 end
            return x*fact(x-1)
        end
        local data=save(fact)
        local f=load(data)
        assert(f(6)==720)
        return data..' / '..save(f)
    elseif i%8==3 then
        local function choose(x,...)
            if x then return 'one\\two',false,3.25 end
            return ...
        end
        local data=save(choose)
        local f=load(data)
        assert(f(false,7,8)==7 and f(true)=='one\\two')
        return data..' / '..save(f)
    elseif i%8==4 then
        local function transform(x) return x+delta end
        setfenv(transform,{delta=i})
        local data=save(transform)
        local f=load(data)
        assert(f(4)==i+4)
        return data..' / '..save(f)
    elseif i%8==5 then
        local shared={}
        local function update(a) shared[1]=a return shared end
        shared[1]=update
        local data=save(shared,update)
        local t,f=load(data)
        assert(t[1]==f and f(41)==t and t[1]==41)
        return data..' / '..save(t,f)
    elseif i%8==6 then
        local function outer()
            local id=count
            local function first() return id end
            local function second() id=id+4 end
            return first,second
        end
        local data=save(outer)
        local f=load(data)
        local a,b=f()
        b()
        assert(a()==i+4)
        return data..' / '..save(f,a,b)
    elseif i%8==7 then
        local function emit(a)
            local t=0
            for j=1,a do t=t+count end
            return t
        end
        local data=save(emit,emit)
        local a,b=load(data)
        assert(a==b and b(5)==5*i)
        return data..' / '..save(b)
    end
    local data=save(add,get,add)
    local a,g,alias=load(data)
    assert(alias==a and i==g())
    assert(a(5)==i+5 and g()==i+5)
    return data..' / '..save(a,g,a)
end
)lua";
static int Run(unsigned n) {
    VM vm;
    vm.Run(source);
    for (unsigned i=0;i<n;++i) std::printf("[%u] %s\n",i,vm.Result(i).c_str());
    return 0;
}
} // namespace korelua
