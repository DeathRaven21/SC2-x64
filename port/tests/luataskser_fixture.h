#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>
#include <cstdint>
#include <fcntl.h>
#include <io.h>

namespace luataskser {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }

static const char* init=R"lua(
collectgarbage('stop')
event={}
done=''
function worker(i,mode)
    local n=i+4
    if mode==1 then n=n+SuspendCurrentThread()
    elseif mode==2 then n=n+WaitFor(event)
    end
    done=done..tostring(n)
end
function build(i,mode)
    task=ForkThread(worker,i,mode)
end
)lua";
static const char* bind=R"lua(
__serialize_name_for_object={[_G]='g',[WaitFor]='wait',[SuspendCurrentThread]='suspend',
                              [event]='event',[event._c_object]='holder'}
__serialize_object_for_name={g=_G,wait=WaitFor,suspend=SuspendCurrentThread,
                             event=event,holder=event._c_object}
)lua";

template<class VM>
static int Run(unsigned count,const char* path) {
    _setmode(_fileno(stdout),_O_BINARY);
    auto* f=std::fopen(path,"w+b");
    if (!f) return 2;
    for (unsigned i=0;i<count;++i) {
        {
            VM input,output;
            unsigned mode=i%3;
            input.Run("build("+std::to_string(i)+","+std::to_string(mode)+")");
            if (mode) input.Tick();
            input.CheckStack(mode);
            std::rewind(f);
            input.Save(f);
            auto n=std::ftell(f);
            Check(n>0 && n<65536);
            std::rewind(f);
            std::string data(n,0);
            Check(std::fread(data.data(),1,data.size(),f)==data.size());
            std::fwrite(data.data(),1,data.size(),stdout);
            std::rewind(f);
            output.Load(f);
            Check(std::ftell(f)==n);
            output.CheckStack(mode);
            if (mode!=1) output.Run("task=nil");
            output.Run("collectgarbage('collect')");
            for (auto* vm:{&input,&output}) {
                if (mode==1) vm->Run("ResumeThread(task)");
                if (mode==2) vm->Set();
                vm->Tick();
                vm->Run("assert(done=='"+std::to_string(i+4+(mode==1))+"')");
                vm->Empty();
            }
        }
        VM::Counts();
    }
    std::fclose(f);
    std::remove(path);
    return 0;
}
} // namespace luataskser
