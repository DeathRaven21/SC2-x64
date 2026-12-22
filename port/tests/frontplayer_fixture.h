#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace frontplayer {
using U=unsigned;
using ID=std::uint64_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U trial,calls;
inline std::string online;
inline ID User() {
    ++calls;
    return (ID(0x83f5e228u^trial)<<32)|(trial*0x450a5137u);
}
inline const char* Display(ID id) {
    Check(U(id)==trial*0x450a5137u && U(id>>32)==(0x83f5e228u^trial));
    calls+=10;
    return online.c_str();
}
inline std::string Label(U i) {
    switch (i%8) {
    case 0:return "";
    case 1:return " ";
    case 2:return "M\xc3\xa9tal";
    case 3:return std::string(15,'a');
    case 4:return std::string(16,'b');
    default:return "Commander-"+std::to_string(i)+std::string((i*17)%64,'x');
    }
}
inline std::string Profile() {
    int selected[]={0,1,2,-5,1103,1000001};
    int index=selected[trial%6];
    std::string current=trial%7?"current="+std::to_string(index)+",":"";
    if (trial%13==1) return "{"+current+"}";
    if (trial%11==2) ++index;
    // The format string produces one path component including its brackets.
    if (trial%5) return "{"+current+"['profiles["+std::to_string(index)+"]']={Name='"+
                        Label(trial/6)+"'}}";
    return "{"+current+"profiles={["+std::to_string(index)+"]={Name='"+
           Label(trial/6)+"'}}}";
}
template<class Probe> int Run(int argc,char** argv) {
    Probe host;
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (trial=0;trial<n;++trial) {
        online=Label(trial);
        host.SetProfile(Profile());
        std::printf("%u",trial);
        for (bool platform:{false,true}) for (bool prefs:{true,false}) {
            calls=0;
            host.Select(platform,prefs);
            auto raw=host.Raw();
            // The caller at 0xc4ae70 requires a non-null ByteString.
            auto name=platform && online.empty()?"[no buffer]":host.Name();
            std::printf(" %u[%s][%s]",calls,raw.c_str(),name.c_str());
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace frontplayer
