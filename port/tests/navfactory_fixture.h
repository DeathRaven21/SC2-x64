#pragma once
#include "navcontrol_fixture.h"
#include <string>

namespace navfactory {
using namespace navcontrol;
struct Case : Frame {
    unsigned kind,destroy;
    bool wait,move,before,blank;
    Case(U i):Frame(i) {
        kind=i%6;destroy=Next()%3;wait=Next()%2;move=Next()%4!=0;
        before=Next()%4==0;blank=Next()%2;
        air=Next()%2;group=false;state=1;queued=true;flying=true;
    }
    std::string Module() const {
        return std::string("mode=")+std::to_string(kind)+R"lua(
calls=0
function import(name)
    assert(name=="/lua/sim/Navigator.lua")
    calls=calls+1
    if mode==0 then return {Navigator={__index={which="plain"}}} end
    if mode==1 then return {Navigator=setmetatable({}, {__call=function() return {which="call"} end})} end
    if mode==2 then return {} end
    if mode==3 then return nil end
    if mode==4 then return {Navigator=setmetatable({}, {__call=function() return nil end})} end
    return setmetatable({}, {__index={Navigator={__index={which="lookup"}}}})
end
function status()
    if current==nil then return "nil" end
    return (current.which or "base")..":"..tostring(calls)..":"..tostring(IsDestroyed(current))
end
)lua";
    }
};
template<class Engine,class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    Engine engine;
    for (U i=0;i<n;++i) {
        Case d(i);
        std::printf("%u ",i);
        Driver t(engine,d);
        t.Blank(d);t.Count();
        t.Make(d);t.Count();t.Show();
        if (d.move) t.Move(d);
        t.Show();t.Tick();t.Show();
        if (d.wait) t.Wait();
        t.Count();
        if (d.before) t.Stop();
        t.Count();t.Drop(d);t.Count();t.Tick();t.Count();t.Status();
        std::putchar('\n');
    }
    return 0;
}
} // namespace navfactory
