#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>
#include <vector>

namespace anires {
using U=uint32_t;
inline U sequence=0;
inline U reads=0;
inline const std::vector<char>* input=nullptr;
inline std::string lastRead;
inline void Check(bool ok,unsigned line=__builtin_LINE(),const char* file=__builtin_FILE()) {
    if (!ok) {
        std::fprintf(stderr,"%s:%u record %u\n",file,line,sequence);
        std::abort();
    }
}

inline std::string Resolve(const char* name) {
    Check(name && *name=='/');
    return std::string("memory")+name;
}
inline std::string Virtual(const char* name) {
    Check(name && std::string(name).find("memory/")==0);
    auto path=std::string(name+6);
    std::printf("virtual %s\n",path.c_str());
    return path;
}
inline std::string Name(const char* extension) {
    auto base=sequence%2 ? "/animations/long-name-" : "/a";
    return base+std::to_string(sequence)+extension;
}
inline void Read(const char* name) {
    Check(input && name);
    lastRead=name;
    ++reads;
}
inline bool Missing() { return sequence%7==3; }
template<class Driver> int Run(U n,const char* filename) {
    Driver d;
    auto* f=std::fopen(filename,"w+b");
    Check(f);
    d.Save(f,n);
    std::rewind(f);
    for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
    std::puts("");
    std::rewind(f);
    d.Load(f,n);
    Check(std::fgetc(f)==EOF);
    std::fclose(f);
    Check(!std::remove(filename));
    std::printf("reads %u\n",reads);
    return 0;
}
} // namespace anires
