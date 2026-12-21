#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <string>

namespace intelreflect {
using gpg::Vector3;
using U=uint32_t;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Record { Vector3 position; float radius; int ticks; };
static_assert(sizeof(Record)==20);

inline void Trace(FILE* file) {
    long size=std::ftell(file);
    Check(size>0);
    std::rewind(file);
    for (long i=0;i<size;++i) std::printf("%02x",std::fgetc(file));
    std::putchar(' ');
    std::rewind(file);
}
inline void Lexical(const std::string& text,unsigned size) {
    Check(text.find("vector<SDelayedSubVizInfo> at 0x")==0);
    auto pos=text.find(", size=");
    Check(pos!=std::string::npos && text.substr(pos+7)==std::to_string(size));
}

template<class Session>
int Run(int argc,char** argv,const char* path) {
    Session::Setup();
    U count=argc>1 ? U(std::atoi(argv[1])):512;
    floats::Random r{0x53b540};
    auto item=[&] { return Record{{r.Finite(),r.Finite(),r.Finite()},r.Finite(),int(r.Next())}; };
    auto* file=std::fopen(path,"w+b");
    if (!file) return 2;
    for (U i=0;i<count;++i) {
        int width=1+int(r.Next()%37),height=1+int(r.Next()%41),step=1+int(r.Next()%6);
        Session s(width,height,step);
        U n=i%12;
        s.Resize(n);
        for (U j=0;j<n;++j) s.Set(j,item());
        s.CheckVector();
        Record fill=item();
        if (i%7==0) fill.radius=floats::FromBits(0x7f811111);
        if (i%5==0) fill.position.y=floats::FromBits(0xff811111);
        if (i&1) s.Reserve(n+19);
        if (n) s.Insert(r.Next()%n,1+r.Next()%8,fill);
        s.CheckVector();
        s.Mutate();
        s.CheckVector();
        std::rewind(file);
        s.Save(file,fill,i%4);
        Trace(file);
        s.Load(file,i%4);
        std::putchar('\n');
    }
    std::fclose(file);
    std::remove(path);
    Session::Finish();
    return 0;
}
} // namespace intelreflect
