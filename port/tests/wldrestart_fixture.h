#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>
namespace wldrestart {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Trial {
    U i;
    int Phase() const { return int(i%18)-2; }
    U Armies() const { return (i*7)%13; }
    U Players() const { return (i*3)%8+1; }
    U Local() const { return (i/8)%Players(); }
    U Source(U army) const { return ((army*7+i)%21)*43+1; }
    bool Record() const { return i&1; }
    bool Manager() const { return i&2; }
    bool Pending() const { return i&4; }
    std::string Map() const { return std::string((i%5)*15,'a')+std::to_string(i); }
    std::string Player(U j) const {
        constexpr U lengths[]={0,15,16,63,7,99};
        return std::string(lengths[(i/7+j)%6],char('A'+(i+j)%26));
    }
};
inline void Query(bool loading,bool active,bool playing,bool stopping,
                  int continued,int afterExit,bool pending,int restarted) {
    std::printf("%d%d%d%d %d %d,%d %d ",loading,active,playing,stopping,
                continued,afterExit,pending,restarted);
}
inline void Show(int phase,const char* map,bool record,bool manager,
                 U armies,const char* name,U index,U id) {
    std::printf("%d %s %d%d %u %s %u %u\n",phase,map,record,manager,armies,name,index,id);
}
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    Driver driver;
    for (U i=0;i<n;++i) driver.Test({i});
    return 0;
}
} // namespace wldrestart
