#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <string>

namespace localdirs {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"directory check failed at %d\n",line);std::abort(); }
}
struct Trial {
    U i;
    std::string Publisher() const {
        return i%4==0?"Gas Powered Games":i%4==1?"G":"Studio-"+std::to_string(i);
    }
    std::string Product() const {
        return i%4==0?"Supreme Commander 2":i%3==1?"Example / Sub":"Game "+std::to_string(i);
    }
    std::string Prefix() const { return i%2?"SC2":"Test"+std::to_string(i); }
    bool Folder(std::wstring& out) const {
        std::printf("root ");
        switch (i%6) {
        case 0:out=L"R:\\profile";break;
        case 1:out=L"Q:/path/\\folder/";break;
        case 2:out=L"X:\\\u03a9\\\u0416";break;
        case 3:out=L"X:\\"+std::wstring(i%120,L'u');break;
        case 4:out=L"";break;
        case 5:return false;
        }
        return true;
    }
    bool Create(const char* path) const {
        std::printf("make[%s] ",path);
        return i%3!=0;
    }
    int Action(U operation,const char* pattern,U flags) const {
        Check(pattern && pattern[std::strlen(pattern)+1]==0);
        std::printf("request[%u %u %s] ",operation,flags,pattern);
        return int(i%17);
    }
};
template<class Client> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    Client c;
    for (U i=0;i<count;++i) {
        Trial t{i};
        std::printf("%u ",i);
        c.Set(t);
        std::printf("[%s] ",c.Game().c_str());
        std::printf("[%s] ",c.Cache().c_str());
        c.Request();
        std::puts("");
    }
    return 0;
}
} // namespace localdirs
