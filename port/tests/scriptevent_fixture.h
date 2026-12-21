#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>
#include <fcntl.h>
#include <io.h>

namespace scriptevent {
inline void Check(bool ok) { if (!ok) std::abort(); }
static const char* init=R"lua(
collectgarbage('stop')
current={} other={}
function rejects(value,expected)
    local ok,msg=pcall(requireEvent,value)
    assert(not ok and string.find(msg,expected,1,true))
end
function verify(i)
    assert(current[1]==i and current[2]==current and not IsDestroyed(current))
    assert(current._c_object==__serialize_object_for_name.holder)
end
)lua";
static const char* bind=R"lua(
__serialize_name_for_object={[current._c_object]='holder'}
__serialize_object_for_name={holder=current._c_object}
)lua";

template<class VM>
static int Run(unsigned count,const char* path) {
    _setmode(_fileno(stdout),_O_BINARY);
    auto* f=std::fopen(path,"w+b");
    if (!f) return 2;
    for (unsigned i=0;i<count;++i) {
        {
            VM input,output;
            unsigned n=1+i%4;
            bool prewait=i%3==1,signaled=i%3==2;
            input.Run("current[1]="+std::to_string(i)+" current[2]=current");
            input.Start(n,signaled);
            if (prewait) input.Tick();
            input.Verify(n,prewait,signaled);
            std::rewind(f);
            input.Save(f);
            auto bytes=std::ftell(f);
            Check(bytes>0 && bytes<65536);
            std::rewind(f);
            std::string data(bytes,0);
            Check(std::fread(data.data(),1,data.size(),f)==data.size());
            std::fwrite(data.data(),1,data.size(),stdout);
            std::rewind(f);
            output.Load(f);
            Check(std::ftell(f)==bytes);
            output.Run("verify("+std::to_string(i)+")");
            output.Verify(n,prewait,signaled);
            output.Tick();
            output.Verify(signaled ? 0 : n,!signaled,signaled);
            if (i%5!=1) {
                output.Set();
                output.Tick();
                output.Verify(0,false,true);
            }
            if (i%2) input.Cancel();
            if (i%7==0) output.Cancel();
            output.End(i%2);
            input.End(!(i%2));
        }
        VM::Counts();
    }
    std::fclose(f);
    std::remove(path);
    return 0;
}
} // namespace scriptevent
