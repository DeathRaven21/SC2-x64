#include <cstdio>
#include <cstdlib>

namespace koredata {
static const char* source=R"lua(
meta={kind='stream'}
function probe(index)
    local i=tonumber(index)
    __serialize_name_for_object={[meta]='meta'}
    __serialize_object_for_name={meta=meta}
    if i%4==0 then
        local mt=getmetatable(stream)
        local tab=getmetatable({})
        assert(mt~=tab and getmetatable(mt)==getmetatable(tab))
        if old then assert(mt==old) end
        old=mt
    end
    if i%4==3 then
        __serialize_name_for_object[stream]='rng'
        __serialize_object_for_name.rng=stream
    end
    local data=serialize.tostring(stream,stream,{stream})
    local a,b,t=serialize.fromstring(data)
    assert(a==b and a==t[1] and type(a)=='userdata')
    assert((a==stream)==(i%4==3))
    if i%4==1 then assert(getmetatable(a)==meta) end
    if i%4==2 then
        local mt=getmetatable(a)
        assert(mt.tag==i and mt.self==a and mt~=link)
    end
    restored=a
    return data
end
)lua";
static int Run(int argc,char** argv) {
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])) : 256;
    VM vm;
    vm.Run(source);
    for (unsigned i=0;i<n;++i) {
        vm.Seed(i,7919u*i+0x8675309u);
        if (i%4==2) vm.Run("link={tag="+std::to_string(i)+",self=stream}");
        if (i%4==1 || i%4==2) vm.Metatable(i%4==1 ? "meta" : "link");
        auto data=vm.Result(i);
        std::printf("[%u] %s\n",i,data.c_str());
        vm.Verify();
    }
    return 0;
}
} // namespace koredata
