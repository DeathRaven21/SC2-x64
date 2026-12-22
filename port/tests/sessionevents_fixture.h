#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace sessionevents {
using U=std::uint32_t;
#define EnsureEvent(ok) do { if (!(ok)) { std::fprintf(stderr,"sessionevents line %d\n",__LINE__);std::abort(); } } while (false)

inline constexpr char script[]=R"(
one={tag='a'} two={tag='b'} three={tag='c'} four={tag='d'}
result=''
local function list(t)
    local s,j='',1
    while t[j] do
        local unit=t[j]
        local valid=unit==one or unit==two or unit==three or unit==four
        s=s..(valid and unit.tag or '?')
        j=j+1
    end
    return '['..s..']'
end
function import(path)
    result=result..(path=='/lua/ui/game/gamemain.lua' and 'i' or '?')
    return {
        OnSelectionChanged=function(old,new,added,removed)
            result=result..list(old)..list(new)..list(added)..list(removed)
            old[1]=nil
            return 23,24
        end,
        OnUserPause=function(value)
            result=result..(value==true and 'p' or value==false and 'r' or '?')
            return 'done'
        end
    }
end
)";
inline constexpr const char* names[]={"one","two","three","four"};
struct Step {
    U before,after;
    bool other,expired;
    U Mask(U index) const {
        switch (index) {
            case 0:return before;
            case 1:return after;
            case 2:return after&~before;
            default:return before&~after;
        }
    }
};

inline U Position(U j) {
    return j%3==1 ? j : (j*7+3)%(j+1);
}
inline void Notice(U key,bool attach) { std::printf("%c%u ",attach?'a':'d',key); }
inline void Record(U size,U cap,U key) { std::printf("%u:%u:%u ",size,cap,key); }

template<class Session> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    Session session;
    for (U i=0;i<n;++i) {
        session.Start();
        if (!i) session.Registry();
        session.Pause(true);
        Step s{i&15,(i>>4)&15,(i&256)!=0,i%37==19};
        session.Select(s);
        session.Pause(false);
        session.Select({s.after,s.after,s.other,false});
        session.Stop();
        std::puts(session.Result().c_str());
    }
    return 0;
}
} // namespace sessionevents
