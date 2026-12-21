#pragma once
#include "float_fixture.h"
#include <string>
#include <vector>

namespace program_test {
using U=std::uint32_t;
static U compiled;
static bool fail;
static std::vector<U> stages[4]{{1,2},{3},{4},{5,6}};
inline void Check(bool ok) { if (!ok) std::abort(); }
static int Compile(const char* path,const char* shader,const char* state,U type,bool a,bool b) {
    std::printf("compile [%s] [%s] [%s] %u %d %d\n",path,shader,state,type,int(a),int(b));
    return fail ? -1 : int(++compiled);
}
static unsigned Unit(int program,const char* name,const char* sampler) {
    std::printf("bind %d [%s] [%s]\n",program,name,sampler);
    const char* names[]{"BatcherMap","YMap","UMap","VMap"};
    for (unsigned i=0;i<4;++i) if (!std::strcmp(name,names[i])) return i;
    std::abort();
}
} // namespace program_test
