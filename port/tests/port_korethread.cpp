#include "kore_runtime.h"
#include "korethread_script.inc"
int main(int argc,char** argv) {
    // Reject invalid continuations before they can be resumed.
    {
        korelua::VM vm;
        vm.Run(R"lua(
            local yield=coroutine.yield
            __serialize_name_for_object={[_G]='_G',[yield]='yield'}
            __serialize_object_for_name={['_G']=_G,yield=yield}
            local co=coroutine.create(function(x) local a=yield(x) return a+x end)
            assert(coroutine.resume(co,10))
            local text=serialize.tostring(co)
            local function reject(from,to)
                local bad,n=string.gsub(text,from,to,1)
                assert(n==1 and not pcall(serialize.fromstring,bad))
            end
            reject('%-2 50 3 3','-2 50 -1 3')
            reject('%-2 50 3 3','-2 1 3 3')
            reject('%-2 50 3 3','-2 2000000 3 3')
            reject('2 0 %-1 0 %-1 1 %d+ 0 1','2 0 -1 0 -1 1 5000 0 1')
            reject('2 0 %-1 0 %-1 1 %d+ 0 1','2 0 -1 0 -1 1 1 0 1')
            local ok,x=coroutine.resume(serialize.fromstring(text),2)
            assert(ok and x==12)
        )lua");
    }
    return korelua::Run(argc>1 ? unsigned(std::atoi(argv[1])) : 2048);
}
