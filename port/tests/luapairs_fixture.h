#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>
#include <fcntl.h>
#include <io.h>

namespace luapairs {
static const char* setup=R"lua(
collectgarbage('stop')
__serialize_name_for_object={[math.abs]='abs'}
__serialize_object_for_name={abs=math.abs}
function make(i)
    world={}
    if i%8==0 then return end
    local t={i,'sim\000data',false}
    t[4]=t
    world={t,t,math.abs,i%2==0,0-i}
    if i%4==1 then world.label='test' end
end
function sparse(i)
    world=setmetatable({[0]=false,[-3]=true,[math.abs]=i,[{}]='key'},{
        __index=function() error('unexpected lookup') end,
        __len=function() return 65535 end})
    for j=1,i%23 do world['tip_'..j]=world end
end
function target()
    writes=0
    world=setmetatable({[5]='previous',host=true},{
        __newindex=function(t,k,v) writes=writes+1 rawset(t,k,v) end})
    world.test=true
    assert(writes==1)
    writes=0
end
function check(i)
    assert(world.host)
    if i%8==0 then assert(world[5]=='previous' and writes==0) return end
    local t=world[1]
    assert(t and t==world[2] and t[1]==i and t[2]=='sim\000data' and t[3]==false and t[4]==t)
    assert(world[3]==math.abs and world[4]==(i%2==0) and world[5]==-i)
    assert((world.label=='test')==(i%4==1))
    assert(writes==0)
end
)lua";

static int Run(int argc,char** argv,const char* path) {
    _setmode(_fileno(stdout),_O_BINARY);
    unsigned count=argc>1 ? unsigned(std::atoi(argv[1])):512;
    auto* file=std::fopen(path,"w+b");
    if (!file) return 2;
    VM from,to;
    from.Run(setup);
    to.Run(setup);
    for (unsigned i=0;i<count;++i) {
        from.Run("make("+std::to_string(i)+")");
        if (from.Count()!=(i%8==0 ? 0u : 5u+unsigned(i%4==1))) std::abort();
        std::rewind(file);
        from.Save(file);
        auto length=std::ftell(file);
        if (length<=0 || length>65536) std::abort();
        std::rewind(file);
        std::string bytes(size_t(length),0);
        if (std::fread(bytes.data(),1,bytes.size(),file)!=bytes.size()) std::abort();
        std::fwrite(bytes.data(),1,bytes.size(),stdout);
        to.Run("target()");
        std::rewind(file);
        to.Load(file);
        if (std::ftell(file)!=length) std::abort();
        to.Run("check("+std::to_string(i)+")");
        to.Run("sparse("+std::to_string(i)+")");
        if (to.Count()!=4+i%23) std::abort();
    }
    std::fclose(file);
    std::remove(path);
    return 0;
}
} // namespace luapairs
