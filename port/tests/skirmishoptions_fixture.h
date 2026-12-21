#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace skirmishoptions {
constexpr const char* script=R"lua(
function LOC(key) return string.gsub(key,"^<LOC .->","") end
function doscript(path,env)
    if path=='/lua/ui/lobby/aitypes.lua' then env.aitypes=types end
end
function setup(seed)
    types={}
    for i=1,seed%8 do
        local n=(i+seed*3)%8
        types[i]={name='<LOC test>Choice '..n..' for match '..seed,key='Style'..n}
    end
    lobby={aitypes=types}
end
)lua";

template<class Client> int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):256;
    Client view;
    view.Script(script);
    for (int i=0;i<n;++i) {
        view.Script("setup("+std::to_string(i)+")");
        view.Read();
        std::putchar('\n');
    }
    return 0;
}
} // namespace skirmishoptions
