#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace entityanim {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }

constexpr auto script=R"lua(
local m=moho.entity_methods
local function note(...)
    result=result..select('#',...)..'/'..tostring((...))..','
    return ...
end
function begin(n)
    result=''
    ids={}
    note(m.AddUserThreadAnimation(actor,'missing.sca',1,true))
    ids[1]=note(m.AddUserThreadAnimation(actor,'clip.sca'))
    ids[2]=note(m.AddUserThreadAnimation(actor,'clip.sca',n%5-2))
    ids[3]=note(m.AddUserThreadAnimation(actor,'clip.sca',n%17*.25,n%2==1))
    for i=4,n%7+4 do ids[i]=note(m.AddUserThreadAnimation(actor,'clip.sca',1,true)) end
end
function change(n)
    note(m.SetUserThreadAnimationRate(actor,ids[1]+.5,n%9*.125))
    note(m.SetUserThreadAnimationLooping(actor,ids[2],n%3==0))
    note(m.SetUserThreadAnimationRate(actor,0,10))
    note(m.SetUserThreadAnimationLooping(actor,0,true))
    note(m.RemoveUserThreadAnimation(actor,ids[3]))
    note(m.RemoveUserThreadAnimation(actor,ids[3]))
end
function finish()
    for k,id in ipairs(ids) do m.RemoveUserThreadAnimation(actor,id) end
end
)lua";

template<class Client> int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):1024;
    Client::Setup();
    {
        Client view;
        for (int i=0;i<n;++i) {
            view.Tick(i*173);
            view.Script("begin("+std::to_string(i)+")");
            view.Show();
            view.Script("change("+std::to_string(i)+")");
            view.Show();
            view.Modify(i&1);
            view.Show();
            view.Script("finish()");
            view.Show();
            std::printf("%s\n",view.Result().c_str());
        }
    }
    Client::Done();
    return 0;
}
} // namespace entityanim
