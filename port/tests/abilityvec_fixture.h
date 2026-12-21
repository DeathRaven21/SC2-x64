#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>

namespace abilityvec {
using U=std::uint32_t;
static U kind,trial,ordinal;
static void Check(bool v,unsigned line=__builtin_LINE(),const char* file=__builtin_FILE()) {
    if (v) return;
    std::fprintf(stderr,"%s:%u %u %u %u\n",file,line,kind,trial,ordinal);
    std::abort();
}

static U Count() { return (trial*7)%13; }
static inline U Code(U i) { return (trial+1)*16+i; }
static inline std::string Label(U code,U index) {
    return std::string(code%29,index%2 ? 'a' : 'X')+std::to_string(code+index);
}
static inline void Lexical(const std::string& name,const std::string& s,void* object) {
    const std::string prefix=name+" at 0x";
    Check(s.compare(0,prefix.size(),prefix)==0);
    char* after;
    Check(std::strtoull(s.c_str()+prefix.size(),&after,16)==reinterpret_cast<std::uintptr_t>(object));
    Check(", size="+std::to_string(Count())==after);
    std::printf("%s<ptr>%s\n",prefix.c_str(),after);
}
template<class Driver, unsigned Variants=3> void Cases(U count,const char* path,U which) {
    kind=which;
    Driver d;
    auto* file=std::fopen(path,"w+b");
    Check(file);
    const unsigned n=(count+Variants-1-which)/Variants;
    d.Save(file,n);
    std::rewind(file);
    for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
    std::puts("");
    std::rewind(file);
    d.Load(file,n);
    Check(std::fgetc(file)==EOF);
    std::fclose(file);
    Check(!std::remove(path));
}
} // namespace abilityvec
