#pragma once
#include "scm_fixture.h"

namespace posetest {
using namespace scmtest;
struct Transform { float data[7]; };
inline Transform Random(floats::Random& r) {
    Transform out{};
    for (auto& f:out.data) f=r.Value()/1024;
    return out;
}
inline bool binary=false;
inline void Emit(const void* p,U count) {
    if (binary) Check(std::fwrite(p,4,count,stdout)==count);
    else Words(p,4*count);
}
inline void Emit(U value) { Emit(&value,1); }
inline void EmitStep() { if (!binary) std::puts(""); }
template<class Driver> void Trace(const std::string& path) {
    floats::Random rng{0x5ede50+trial};
    float scale=trial%8 ? rng.Value()/512 : (trial%16 ? 0.f : -0.f);
    Driver d(path,scale);
    U n=Get(file.data()+44);
    d.Snapshot(n);
    if (binary) return;
    const Transform identity{{1,0,0,0,0,0,0}};
    d.Controls();
    d.Copy(0);
    for (U i=0;i<16;++i) {
        U index=rng.Next()%n;
        auto value=(i==1 || i==10) && trial%4==0 ? identity : Random(rng);
        switch (i) {
        case 0: d.Set(value); break;
        case 1: case 9: d.Rotate(index,value); break;
        case 2: case 10: d.Translate(index,value); break;
        case 3: case 11: d.TransformBy(index,value); break;
        case 4: d.Mark(index); break;
        case 5: d.SetLocal(index,value); break;
        case 6: d.Absolute(index); break;
        case 7: case 12: d.Visible(index,i==12,trial%2); break;
        case 8: d.Set(value); d.Set(value); break;
        case 13: d.Copy(1); break;
        case 14: d.Copy(2); break;
        case 15: d.Reset(); break;
        }
        d.Snapshot(n);
    }
    d.Copy(3);
}

template<class Driver,class Fn> int RunMeshes(int argc,char** argv,Fn trace) {
    binary=argc>1 && std::string(argv[1])=="--input";
    Driver::Setup();
    if (binary) {
        _setmode(_fileno(stdin),_O_BINARY);
        _setmode(_fileno(stdout),_O_BINARY);
        U h[3]{};
        while (std::fread(h,sizeof h,1,stdin)) {
            Check(h[0] && h[0]<4096 && h[1]>=64 && h[1]<=(32u<<20));
            std::string name(h[0],0);
            file.resize(h[1]);
            Check(std::fread(name.data(),1,h[0],stdin)==h[0]);
            Check(std::fread(file.data(),1,h[1],stdin)==h[1]);
            Check(Get(file.data())==Get("MODL"));
            trace(name);
            ++trial;
        }
        Check(std::feof(stdin));
    } else {
        U n=argc>1 ? U(std::atoi(argv[1])) : 128;
        for (trial=0;trial<n;++trial) {
            Generate(trial);
            trace("/test/bind-"+std::to_string(trial)+".scm");
        }
    }
    Driver::Finish();
    return 0;
}
template<class Driver> int Run(int argc,char** argv) {
    return RunMeshes<Driver>(argc,argv,Trace<Driver>);
}
} // namespace posetest
