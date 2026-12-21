#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>

namespace squadvec {
using U=std::uint32_t;
static U step,ordinal;
inline void Require(bool ok) {
    if (ok) return;
    std::fprintf(stderr,"squadvec %u %u\n",step,ordinal);
    std::abort();
}
inline unsigned Count() { return (step*13)%23; }
inline unsigned Code(unsigned i) { return step*32+i; }
inline std::string Label(unsigned code,int field) {
    std::string value((code+field*7)%45,char('A'+code%23));
    if (!value.empty() && code%7==0) value[value.size()/2]='\0';
    return value;
}
inline void Lexical(const char* name,const std::string& text,void* object) {
    auto prefix=std::string(name)+" at 0x";
    Require(text.compare(0,prefix.size(),prefix)==0);
    char* suffix;
    Require(std::strtoull(text.c_str()+prefix.size(),&suffix,16)==reinterpret_cast<std::uintptr_t>(object));
    Require(", size="+std::to_string(Count())==suffix);
    std::printf("%s<ptr>%s\n",prefix.c_str(),suffix);
}
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1 ? std::atoi(argv[1]) : 256;
    Driver driver;
    const char* path="squadvec.tmp";
    auto file=std::fopen(path,"w+b");
    Require(file);
    for (bool read:{false,true}) {
        driver.Process(file,n,read);
        if (read) Require(std::fgetc(file)==EOF);
        else {
            std::rewind(file);
            for (int ch;(ch=std::fgetc(file))!=EOF;) std::printf("%02x",ch);
            std::puts("");
            std::rewind(file);
        }
    }
    std::fclose(file);
    Require(!std::remove(path));
    return 0;
}
} // namespace squadvec
