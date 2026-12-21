#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace underlay {
using U=std::uint32_t;
constexpr auto init=R"(
one,two={},{}
function set(u,name)
    assert(select('#',methods.SetStrategicUnderlay(u,name))==0)
end
)";
inline bool Load(const char* path,unsigned char (&bytes)[256]) {
    std::printf("load[%s]",path);
    if (std::strstr(path,"missing")) return false;
    for (U i=0;i<sizeof bytes;++i) bytes[i]=static_cast<unsigned char>(i*23+7);
    return true;
}
inline void Icon(const char* name,U owners,U width,U height,U border) {
    std::printf(" [%s] %u.%u.%u.%u",name,owners,width,height,border);
}
inline void Info(const char* name,const char* category,const char* help) {
    std::printf("%s [%s] [%s]\n",name,category,help);
}
template<class T> int Run(int argc,char** argv) {
    T driver;
    const char* values[]={"'TaNk'","'tank'","'TANK'","'/absolute.dds'","''","'tank'",
        "'MISSING'","'Folder\\\\Icon'","'folder/icon'","'C:\\\\temp\\\\ignored'",
        "'/bad'","''","'VeryLongStrategicIconName'","'Two Words'","'../other'",
        "'Icon\\000ignored'","17","'missing'","''","'a:b'","'//host/icon'"};
    auto n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        auto value=values[i%(sizeof(values)/sizeof(*values))];
        std::string code=(i%2 ? "set(two,":"set(one,")+std::string(value)+")";
        driver.Apply(code,i%7==0);
        std::puts("");
    }
    return 0;
}
} // namespace underlay
