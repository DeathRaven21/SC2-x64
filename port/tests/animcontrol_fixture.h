#pragma once
#include "scm_fixture.h"
#include "sca_fixture.h"

namespace animtest {
using scmtest::U;
using scmtest::Check;
using scmtest::trial;
using scmtest::Get;
using scatest::file;

inline bool binary=false;
inline void Emit(const void* p,U words) {
    if (binary) Check(std::fwrite(p,4,words,stdout)==words);
    else scmtest::Words(p,words*4);
}
inline void Emit(U value) { Emit(&value,1); }
inline void Step() { if (!binary) std::puts(""); }

inline void Generate(U index) {
    scmtest::Generate(index);
    scatest::Generate(index);
    floats::Random rng{0xb31e30+index};
    U version=Get(file.data()+4),bones=Get(file.data()+16);
    char* name=file.data()+Get(file.data()+20);
    for (U i=0;i<bones;++i) {
        name[5]='_';
        if (index%4==0) name[6]=char('0'+bones-1-i);
        if (index%7==1) name[6]='0';
        if (index%11==3) name[0]='J';
        name+=std::strlen(name)+1;
    }
    auto transform=[&](char* p) {
        for (U i=0;i<7;++i) scmtest::Put(p+4*i,floats::Bits(rng.Value()/1024));
    };
    char* data=file.data()+Get(file.data()+28);
    transform(data);
    data+=28;
    if (version>100) {
        for (U i=0;i<bones;++i) {
            U n=Get(data);
            data+=4;
            for (U j=0;j<n;++j,data+=32) transform(data+4);
        }
    } else {
        for (U i=0;i<Get(file.data()+8);++i) {
            data+=8;
            for (U j=0;j<bones;++j,data+=28) transform(data);
        }
    }
    Check(data==file.data()+file.size());
}

template<class Driver> void Trace(const std::string& path,const std::string& mesh,bool valid) {
    U bones=Get(file.data()+16),count=Get(scmtest::file.data()+44);
    float duration=floats::FromBits(Get(file.data()+12));
    Driver d(path,mesh,trial%4);
    d.Header(count);
    if (!valid) { d.Invalid(); return; }
    for (float t:{-2.f,-1.f,-.125f,-0.f,0.f,.00001f,.001f,.3125f,.5f,.99999f,1.f,1.5f,3.f}) {
        d.Time(t*duration);
        for (U i=0;i<count;++i) d.Sample(i);
        Step();
    }
    // Probe every key stream independently too, even if no paired mesh
    // references a particular bone. Restore the actual remap before release.
    d.IdentityMap(bones);
    for (float t:{0.f,.17f,.625f,.9f,1.f}) {
        d.Time(t*duration);
        for (U i=0;i<bones;++i) d.Sample(i);
        Step();
    }
}

template<class Driver,void (*TraceCase)(const std::string&,const std::string&,bool)=Trace<Driver>>
int Run(int argc,char** argv) {
    binary=argc>1 && std::string(argv[1])=="--input";
    Driver::Setup();
    if (binary) {
        _setmode(_fileno(stdin),_O_BINARY);
        _setmode(_fileno(stdout),_O_BINARY);
        U h[5]{};
        while (std::fread(h,sizeof h,1,stdin)) {
            Check(h[0] && h[0]<4096 && h[1]>=36 && h[1]<=(32u<<20));
            Check(h[2] && h[2]<4096 && h[3]>=64 && h[3]<=(32u<<20));
            std::string path(h[0],0),mesh(h[2],0);
            file.resize(h[1]);
            scmtest::file.resize(h[3]);
            Check(std::fread(path.data(),1,h[0],stdin)==h[0]);
            Check(std::fread(file.data(),1,h[1],stdin)==h[1]);
            Check(std::fread(mesh.data(),1,h[2],stdin)==h[2]);
            Check(std::fread(scmtest::file.data(),1,h[3],stdin)==h[3]);
            Check(Get(file.data())==Get("ANIM") && Get(scmtest::file.data())==Get("MODL"));
            TraceCase(path,mesh,h[4]!=0);
            ++trial;
        }
        Check(std::feof(stdin));
    } else {
        U n=argc>1 ? U(std::atoi(argv[1])) : 256;
        for (trial=0;trial<n;++trial) {
            Generate(trial);
            std::string stem=trial%3 ? "/anim/test-"+std::to_string(trial) : "/c"+std::to_string(trial);
            TraceCase(stem+".sca",stem+".scm",true);
        }
    }
    Driver::Finish();
    return 0;
}
} // namespace animtest
