#pragma once
#include "aniresource_fixture.h"
#include "sca_fixture.h"

namespace scadump {
using namespace anires;
inline U logs=0;
inline void Line(int category,const std::string& text) {
    std::printf("L%d[%s]",category,text.c_str());
    ++logs;
}
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    input=&scatest::file;
    Driver d;
    for (sequence=0;sequence<n;++sequence) {
        U i=sequence,kind=i%11;
        bool enabled=kind!=3;
        bool request=kind>=4;
        auto name=Name(".sca");
        if (i%5==1) name.insert(1,"unit animation ");
        if (kind==2) name.clear();
        scatest::Generate(i);
        auto& file=scatest::file;
        U bones=scatest::Word(file.data()+16);
        if (i%17==0) {
            bones=0;
            scatest::Put(file.data()+16,0);
        }
        scatest::Put(file.data()+12,floats::Bits(float(int(i%79)-19)*.03125f));
        if (Missing()) file.clear();
        std::string text=i%2?"dumpSCAinfo":"DumpSCAInfo";
        text+=" \""+name+"\"";
        if (kind>=8) text+=" ignored";
        logs=reads=0;
        lastRead.clear();
        if (kind<2) d.Direct(kind);
        else d.Run(text.c_str(),enabled);
        d.Trace();
        Check(reads==U(request));
        Check(!request || lastRead==Resolve(name.c_str()));
        Check(logs==(request && !Missing()?4+(bones?1+bones:0):0));
        std::puts("");
    }
    return 0;
}
} // namespace scadump
