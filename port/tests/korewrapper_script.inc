#include <cstdlib>
#include <cstdio>
#include <fcntl.h>
#include <io.h>

namespace korewrapper {
static const char* setup=R"lua(
collectgarbage('stop')
local y=coroutine.yield
__serialize_name_for_object={[_G]='_G',[y]='yield'}
__serialize_object_for_name={['_G']=_G,yield=y}
function build(i)
    local offset=3
    local function work(value,...)
        local x=y(value+offset)
        local r=...
        return x+r+offset
    end
    t=coroutine.create(work)
    if i%3~=0 then
        local ok,x=coroutine.resume(t,i,i+2)
        assert(ok and x==i+3)
        if i%3==2 then assert(coroutine.resume(t,i)) end
    end
end
function check(i)
    if i%3==0 then
        local ok,x=coroutine.resume(t,i,i+2)
        assert(ok and x==i+3)
    end
    if i%3~=2 then
        local done,r=coroutine.resume(t,4)
        assert(done and r==i+9)
    end
    assert(coroutine.status(t)=='dead')
end
)lua";

static int Run(int argc,char** argv,const char* path) {
    _setmode(_fileno(stdout),_O_BINARY);
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])) : 512;
    auto* f=std::fopen(path,"w+b");
    if (!f) return 2;
    VM from,to;
    from.Run(setup);
    to.Run(setup);
    for (unsigned i=0;i<n;++i) {
        std::rewind(f);
        from.Run("build("+std::to_string(i)+")");
        from.Save(f,i&1);
        auto length=std::ftell(f);
        if (length<=0 || length>65536) std::abort();
        std::rewind(f);
        std::string data(length,0);
        if (std::fread(data.data(),1,length,f)!=data.size()) std::abort();
        std::fwrite(data.data(),1,length,stdout);
        std::rewind(f);
        to.Load(f,i&1,i&2);
        if (std::ftell(f)!=length) std::abort();
        to.Run("check("+std::to_string(i)+")");
    }
    std::fclose(f);
    std::remove(path);
    return 0;
}
} // namespace korewrapper
