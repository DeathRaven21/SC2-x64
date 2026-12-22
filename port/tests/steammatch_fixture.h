#pragma once
#include "steamowner_fixture.h"
#include "gsmgame_fixture.h"

namespace steammatch {
using namespace steamowner;
struct Case : Trial {
    U slot(U slot) const { return index*3+slot; }
    U key(U slot) const { return gsmplayer::Bits(this->slot(slot),0x10); }
    bool startVoice() const { return index%4!=0; }
    bool ranked() const { return index%7!=2; }
    bool slotPresent(U slot) const {
        return ranked() || slot!=((index/7)%2);
    }
    bool readable() const { return index%17!=5; }
    bool stats() const { return index%9!=4; }
    bool listener() const { return index%8!=5; }
    U state() const { return index%11==3?0:index%5==2?3:4; }
    U kind() const { return index%3?2:index/3%4; }
    U rating() const { return index%7?Key(7)%3300:U(Key(7)); }
    float range() const { return float(int(Key(8)%3200)-50)*0.75f; }
    static void Voice(U id,const char* name) { std::printf(" voice(%u,%s)",id,name); }
    static void Boards() { std::printf(" requestboards"); }
    static void Notify(bool manager,U event,U low,U high,const char* me,U rating,
                       const char* other,U theirRating) {
        std::printf(" event(%u.%u.%u.%u.%s.%u.%s.%u)",U(manager),event,low,high,
                    me,rating,other,theirRating);
    }
    static void Result(U joined,U launched,U state,U progress,U value,U started,U finished,
                       float rating,U ladder,U amount) {
        std::printf(" end(%u.%u.%u.%u.%u.%u.%u.%.4f.%u.%u)",joined,launched,state,progress,
                    value,started,finished,double(rating),ladder,amount);
    }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Case c{{i}};
        std::printf("%u",i);
        {
            Host host(c);
            host.Exercise();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace steammatch
