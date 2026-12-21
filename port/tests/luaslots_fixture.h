#pragma once
#include <cstdlib>
#include <cstdio>
#include <string>

namespace luaslots {
template<class Driver> int Run(int count) {
    Driver d;
    for (int i=0;i<count;++i) {
        // The table has no holes, a negative key and a metatable which
        // distinguishes raw access from ordinary numeric indexing.
        auto input="sample=setmetatable({[-3]='neg',[0]='',true,false,'hello\\000world',{},"
                   "{11,12,13},'"+std::string(i%36,'x')+"',"+std::to_string(i*123-6743)+
                   ",-0.125,0.00000125,1.23e+24,0.1,function() end},"
                   "{__index=function() return 'fallback' end})";
        d.Push(input);
        for (int slot=-2;slot<=2;++slot) d.Trace(slot);
        for (int key=-4;key<=14;++key) d.Fetch(key,(i+key)&1 ? -1 : 1);
        d.Clear();
        d.Userdata(unsigned(i%64));
        std::putchar('\n');
    }
    return 0;
}
}
