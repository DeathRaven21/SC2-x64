#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace skirmishaitypes {
constexpr const char* script=R"lua(
function LOC(key) return string.gsub(key,"^<LOC .->","") end
function setup(seed)
    reads=0
    failed=(seed%17==16)
    dynamic=(seed%4==3)
    local types={}
    for i=1,seed%8 do
        local n=(i+seed*3)%6
        types[i]={name='<LOC test>Choice '..n..' for row '..i..' and match '..seed,key='Style'..n}
    end
    if seed%3==1 then types.extra={name='<LOC test>Tail '..seed,key='named'} end
    if seed%5==2 then types[2]=nil end
    lobby={aitypes=types}
end
function step()
    reads=reads+1
    if dynamic then
        lobby.aitypes[1]={key='Style'..(reads%3),name='<LOC test>Changing label '..reads}
    end
end
function doscript(path,env)
    if path~='/lua/ui/lobby/aitypes.lua' then return end
    step()
    if failed then error('missing script') end
    env.aitypes=lobby.aitypes
end
)lua";

template<class Client> int Run(int argc,char** argv) {
    const int n=argc>1?std::atoi(argv[1]):256;
    Client view;
    view.Script(script);
    view.Init();
    for (int i=0;i<n;++i) {
        view.Script("setup("+std::to_string(i)+")");
        view.Fail(i%17==16);
        auto size=view.Length(),count=view.Count();
        std::printf("%u %u ",size,count);
        for (const auto& name:view.Names()) std::printf("%s|",name.c_str());
        for (unsigned j=0;j<9;++j) {
            auto search=j==8?std::string("named"):(j==7?"style":"Style")+std::to_string(j%7);
            auto key=view.Key(j);
            int where=view.Index(search);
            auto name=view.Name(search);
            std::printf("%s:%d:%s|",key.c_str(),where,name.c_str());
        }
        view.Script("assert(reads==30)");
        view.Check();
        std::putchar('\n');
    }
    return 0;
}
} // namespace skirmishaitypes
