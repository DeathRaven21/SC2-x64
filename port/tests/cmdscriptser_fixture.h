#pragma once
#include "aniresource_fixture.h"
#include <string>

namespace cmdscriptser {
using anires::Check;
using anires::U;
constexpr auto registerMeta="local m=getmetatable(current._c_object) "
    "__serialize_name_for_object={[m]='holdermeta'} __serialize_object_for_name={holdermeta=m}";
inline std::string Setup(U n) {
    return "current={} payload={"+std::to_string(n)+",false,'inside'} current[1]=payload";
}
inline std::string Verify(U n) {
    return "assert(current[1]==payload and payload[1]=="+std::to_string(n)+
        " and not payload[2] and payload[3]=='inside') "
        "current.TaskTick=function(self) return self[1][1]%17-4 end";
}
template<class Driver> int Cases(int argc,char** argv,const char* path) {
    U rounds=argc>1?U(std::atoi(argv[1])):512;
    Driver::Init();
    {
        Driver d;
        for (U n=0;n<rounds;++n) {
            anires::sequence=n;
            FILE* file=std::fopen(path,"w+b");
            Check(file);
            d.Save(file,n);
            std::rewind(file);
            for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
            std::rewind(file);
            d.Load(file,n);
            Check(std::fgetc(file)==EOF);
            std::fclose(file);
            std::puts("");
        }
    }
    Check(!std::remove(path));
    Driver::Finish();
    return 0;
}
} // namespace cmdscriptser
