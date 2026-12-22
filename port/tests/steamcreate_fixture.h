#pragma once
#include "steammatch_fixture.h"

namespace steamcreate {
using namespace steamowner;
struct Case : steammatch::Case {
    bool rankedRequest() const { return index%3!=0; }
    unsigned kind() const { return index%3; }
    unsigned mode() const { return rankedRequest()?(index%4==0?4u:3u):index%2; }
    unsigned progress() const { return index%11==7?3u:2u; }
    bool network() const { return mode()!=4 && index%7!=0; }
    int ladder() const { return int(index%8)-2; }
    unsigned faction() const { return (index+23)%7; }
    bool flag() const { return index%2; }
    unsigned result() const { return index%5?1:3; }
    Id lobby() const { return Key(22); }
    int disconnects() const { return int(Key(10)%19)-6; }
    int completions() const { return int(Key(77)%330)-40; }
    Id Create(int visibility,unsigned slots) const {
        std::printf(" create(%d.%u)",visibility,slots);
        return index%13?Key(32):0;
    }
    static void Result(bool ok) { std::printf(" hosted%u",U(ok)); }
    bool Host(Id id,const char* name,float rating,U slot,U faction,U active,U flag,float ratio) {
        std::printf(" host(%llx.%s.%.4f.%u.%u.%u.%u.%.8f)",Wide(id),name,double(rating),slot,
                    faction,active,flag,double(ratio));
        return index%7!=3;
    }
    static bool Metadata(Id id,const char* key,const char* value) {
        if (!std::strcmp(key,"name") || !std::strcmp(key,"LobbyReady"))
            std::printf(" %llx.%s(%s)",Wide(id),key,value);
        return true;
    }
};
inline void State(U state,U kind,U progress,Id lobby,Id request,Id data) {
    std::printf(" [%u.%u.%u.%llx.%llx.%llx]",state,kind,progress,Wide(lobby),Wide(request),Wide(data));
}
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Case c{{{i}}};
        std::printf("%u",i);
        {
            Host host(c);
            host.Start();
            host.Show();
            host.Result(c.lobby(),c.result(),i%4==2);
            host.Show();
            host.Result(c.lobby()+1,1,false);
            host.Show();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace steamcreate
