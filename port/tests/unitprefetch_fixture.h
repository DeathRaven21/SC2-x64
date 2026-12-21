#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace unitprefetch {
using U=unsigned;
constexpr char init[]=R"(
unit={}
function request(x)
    assert(select('#',methods.PrefetchMeshes(unit,x))==0)
end
)";
struct Case {
    U seed;
    U Count() const { return (seed>>3)%6; }
    std::string Path(U j) const {
        if (seed & (1u<<(8+j))) return {};
        return "part"+std::to_string((j+(seed>>15))%4)+".scm";
    }
    std::string Program() const {
        std::string script="request(nil) request(17) request('model') request({}) ";
        const char* args[]={"'model'","'MoDeL'","'not-there'","false","37","{}","'model'","'model'"};
        U bits=seed;
        for (U j=0;j<2;++j) {
            script+="request({";
            for (U i=0;i<4;++i,bits>>=3) {
                script+=args[bits&7];script+=",";
            }
            script+="part='model'}) ";
        }
        return script;
    }
};
inline void Lookup(const char* id) { std::printf(" [%s]",id); }
inline void Requested(const char* path) { std::printf(" %s",path); }

template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Case c{0x47191u+0x9e3779b9u*i};
        Driver d(c);
        U n=d.Play(c);
        std::printf(" %u\n",n);
    }
    return 0;
}
} // namespace unitprefetch
