#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace gsmtest {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"session signal check at %d\n",line);std::abort(); }
}
inline void Heard(U who,U first=0,U second=0) {
    std::printf(" [%u,%08x,%08x]",who,first,second);
}
inline void Show(const std::vector<U>& ids) {
    std::printf(" %zu.",ids.size());
    for (U id:ids) std::printf("%u",id);
}
struct Trial {
    U i;
    int Kind() const {
        static const int values[]{0,1,4,5,6,11,13};
        return values[i%7];
    }
    U Value() const { return (i*1664525u)^0xff31aff0u; }
    U Player() const { return i*3+7; }
    bool Success() const { return i%2; }
};
template<class Client> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):128;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    for (U i=0;i<count;++i) {
        Client host;
        Trial t{i};
        const int kind=t.Kind();
        std::printf("%u.%d",i,kind);
        for (U j=0;j<(i%17);++j) {
            int id=-1-int((j*5+i)%17);
            Check(host.Add(id,1+j%3));
            Check(host.Probe(id,2));
        }
        Show(host.Copy(-1-int(i%17)));
        Check(!host.Add(kind,0) && !host.Probe(kind,1));
        Show(host.Copy(kind));
        for (U j=0;j<i%9;++j) {
            int key=(j%4==1)?int(100+i%23):kind;
            Check(host.Add(key,1+(j*7+i)%3));
        }
        Show(host.Copy(kind));
        bool accepted=host.Probe(kind,3);
        Check(!host.Probe(kind,0));
        Show(host.Copy(kind));
        std::printf(" result%u",U(accepted));
        host.Fire(t);
        host.PrintState();
        Check(host.Add(kind,2));
        Check(host.Probe(kind,1));
        host.Fire(t);
        host.PrintState();
        Show(host.Copy(kind));
        Show(host.Copy(100+i%23));
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmtest
