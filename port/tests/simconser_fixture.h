#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <io.h>
#include <string>

namespace consolearchive {
using U=std::uint32_t;
inline void Require(bool value) { if (!value) std::abort(); }
inline void Emit(U word) { Require(std::fwrite(&word,sizeof(word),1,stdout)==1); }
inline void Emit(const std::string& text) {
    Emit(U(text.size()));
    Require(std::fwrite(text.data(),1,text.size(),stdout)==text.size());
}

constexpr const char* names[]={"sim_TestVarBool","sim_TestVar","sim_TestVarUByte",
                               "sim_TestVarFloat","sim_TestVarStr"};
struct Sample {
    U n;
    bool Present(U index) const { return (n>>index)&1; }
    bool Prior(U index) const { return (n>>(5+index))&1; }
    bool Unknown() const { return !(n%17); }
    bool Function() const { return !(n%31); }
    bool Override() const { return !(n%9); }
    U Word(U index) const {
        if (index==0) return U(!(n%3));
        if (index==1) return n*61273141u-1457;
        if (index==2) return (n*77u+1u)&255;
        float f=float(int(n*41%39593)-951)*.0625f;
        U raw;
        std::memcpy(&raw,&f,4);
        return raw;
    }
    std::string Text() const {
        return n%11 ? std::string(n%39,char('a'+n%26))+" ; "+std::to_string(n):"";
    }
    template<class Write> void Prefix(Write write) const {
        if (Unknown()) { write("no_such_simulation_variable"); write("17"); }
        if (Function()) { write("archiveFunc"); write("ignored"); }
        if (Override()) { write("sIM_TESTvAR"); write("-13"); }
    }
};

template<class Driver> int Run(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    Driver::Register();
    FILE* file=std::tmpfile();
    Require(file);
    int cases=argc>1 ? std::atoi(argv[1]):1024;
    for (int n=0;n<cases;++n) {
        Sample input{U(n)};
        std::rewind(file);
        { Driver save; save.Save(file,input); }
        auto bytes=std::ftell(file);
        Require(bytes>0);
        std::rewind(file);
        for (long i=0;i<bytes;++i) std::putchar(std::fgetc(file));
        std::rewind(file);
        { Driver load; load.Load(file,input); }
        Require(std::ftell(file)==bytes);
    }
    std::fclose(file);
    Driver::Finish();
    return 0;
}
} // namespace consolearchive
