#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace researchtabs {
using U=std::uint32_t;
constexpr const char* options[]={"LAND","rb_land","rb_aIR","rb_naval","2_air","rb_structures",
    "rb_commander","rb_long_field_over_15","rb_"};
constexpr const char* requests[]={"LAND","land","AIR","nAvAL","STRUCTURES","Commander",
    "long_field_over_15","no_such_field","","D"};
constexpr U count=sizeof(options)/sizeof(*options);
inline void Texture(const char* name) { std::printf("img:%s ",name); }
inline void Send(int index,int code) { std::printf("ev:%d:%d ",index,code); }
inline void Rebuild(const char* name) { std::printf("build:%s ",name); }
inline void Tip() { std::printf("tip "); }
inline void Dump(const char* faction,const char* category,const std::string& group,
                 const char* label,int selected,U mask) {
    std::printf("%s|%s|%s|%s %d:%x ",faction,category,group.c_str(),label,selected,mask);
}
template<class T> int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):256;
    for (int i=0;i<n;++i) {
        std::printf("%d ",i);
        const char* name=requests[i%10];
        T t(i/10);
        t.State(false);
        t.Select(name);
        t.State(true);
        t.Command(name);
        t.State(false);
        t.Command(name);
        t.State(true);
        t.Command(requests[(i+3)%10]);
        t.State(false);
        std::puts("");
    }
    return 0;
}
} // namespace researchtabs
