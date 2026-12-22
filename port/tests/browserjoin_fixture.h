#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace browserjoin {
using U=unsigned;
inline U trial;
inline bool silent;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"browser join %u %d\n",trial,line);std::abort(); }
}
inline bool Bit(U n) { return (trial*0x9e3779b9u>>n)&1; }
inline U Selected() { return (trial/7)%14-1; }
inline U Way() { return trial%8; }
inline U Tab() { return trial/8%3; }
inline bool Exists() { return trial%11!=2; }
inline bool Busy() { return trial%13==8; }
inline bool Locked(bool friendList) { return friendList?Bit(7):Bit(11); }
inline bool Accepted() { return Bit(16); }
inline const char* LocalName() { return Bit(12)?"local":"longer synthetic local player"; }
inline const char* Phrase() { return Bit(13)?"word":"synthetic fixture phrase"; }
inline U Key() { return Bit(17)?1:2; }
inline U Error() { return (trial/3)*127; }
inline std::string Localize(const char* group,const char* id) {
    return std::string(group?group:"-")+"/"+id;
}
inline void Send(const char* label,U value=0) { if (!silent) std::printf(" %s=%u",label,value); }
inline bool Submit(const char* user,U game,U key,U slot,bool current) {
    Check(!std::strcmp(user,LocalName()) && key==~0u && current);
    if (!silent) std::printf(" join[%s/%u/%u]",user,game,slot);
    return Accepted();
}
inline void Prompt(const char* text,const char* label) { if (!silent) std::printf(" D[%s/%s]",text,label); }
inline void State(bool group,bool focused,bool selected,bool dialog,U status,U reason,
                  U servers,U friends,bool active,bool current,const std::string& value) {
    std::printf(" %d%d%d%d:%u/%u:%u,%u:%d%d[%s]",group,focused,selected,dialog,status,reason,
                servers,friends,active,current,value.c_str());
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        Probe p;
        p.Show();
        p.Request();
        p.Show();
        p.Input();
        p.Show();
        p.Finish();
        p.Show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace browserjoin