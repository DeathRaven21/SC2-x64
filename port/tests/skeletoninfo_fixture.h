#pragma once
#include "scm_fixture.h"

namespace skeletoninfo {
using scmtest::U;
using scmtest::Check;
using scmtest::file;
constexpr char command[]="dbg_DumpSkeletonInfo";
inline void Log(const char* s) { std::printf("{%s}",s); }
struct Plan {
    U i;
    bool Session() const { return i%23!=0; }
    bool Model() const { return i%17!=0; }
    bool Select(U j) const { return j==0 ? i%13!=0 : j==1 ? i%9==0 : i%5==0; }
    bool Expired() const { return i%3!=0; }
    const char* Name() const { return i&1?"long_material_model":"u123"; }
    bool Visible(U j) const { return ((i+j*11)%7)<4; }
    U Lods() const { return i%11==0?0:1+(i%4); }
    U Level(U j) const {
        if (!j) return i%31?2:1;
        return (i+j*3+j/2)%4;                                               // null, no SCM, primary or alternate
    }
};
template<class Host> int Run(int count) {
    Host host;
    for (U i=0;i<U(count);++i) {
        scmtest::trial=i;
        std::printf("%u ",i);
        floats::Random random{i+0xa36020};
        U sizes[]={0,1,2,31,32,33,40,41,42,63,95,191};
        std::vector<U> names(sizes[(i/3)%12]);
        for (auto& v:names) v=(i/36)%2?random.Next()%9:random.Next();
        int budget=i%3==0?0:i%3==1?1:int(names.size());
        host.Sort(names,budget);
        for (auto v:names) std::printf(" %x",v);
        scmtest::Generate(i);
        if (i%5==0) scmtest::Put(file.data()+12,scmtest::Get(file.data()+44));
        host.Invoke(Plan{i});
        std::puts("");
    }
    return 0;
}
} // namespace skeletoninfo
