#pragma once
#include "float_fixture.h"
#include <algorithm>
#include <fcntl.h>
#include <io.h>
#include <string>
#include <vector>

namespace scmtest {
using U=uint32_t;
using Data=std::vector<char>;
inline U trial=0;
inline Data file;
inline void Check(bool ok,unsigned line=__builtin_LINE(),const char* path=__builtin_FILE()) {
    if (!ok) {
        std::fprintf(stderr,"%s:%u trial %u\n",path,line,trial);
        std::abort();
    }
}
inline U Get(const char* p) { U x; std::memcpy(&x,p,4); return x; }
inline void Put(char* p,U x) { std::memcpy(p,&x,4); }
inline void Append(const void* p,size_t n) {
    auto* bytes=static_cast<const char*>(p);
    file.insert(file.end(),bytes,bytes+n);
}
inline U Section(const char* tag) {
    file.resize(((file.size()+35)/32)*32-4,char(0xbb));
    Append(tag,4);
    return U(file.size());
}

inline void Generate(U seed) {
    floats::Random rng{seed+0x5d7650};
    const U versions[]={3,5,6,7,8};
    U version=versions[seed%5],bones=seed%7 ? 1+rng.Next()%14 : 33+rng.Next()%46;
    U vertices=3+rng.Next()%99,indices=3*(vertices-2);
    U h[14]={Get("MODL"),version,0,1+bones/2,0,0,vertices,0,indices,0,0,bones,0,0};
    file.assign(56,char(0));
    Check(Section("NAME")==64);
    std::vector<U> names;
    for (U i=0;i<bones;++i) {
        auto name="joint_"+std::to_string(seed%4 ? i : i%3);
        names.push_back(U(file.size()));
        Append(name.c_str(),name.size()+1);
    }
    h[2]=Section("SKEL");
    for (U i=0;i<bones;++i) {
        float s=(rng.Next()&1) ? 1.f : -1.f;
        float axes[16]{s,0,0,0,0,0,-s,0,0,1,0,0,rng.Value(),rng.Value(),rng.Value(),1};
        float local[7]={rng.Value(),rng.Value(),rng.Value(),.5f,-.5f,s*.5f,.5f};
        U meta[]={names[i],i ? rng.Next()%i : ~0u,0,0};
        Append(axes,sizeof axes);
        Append(local,sizeof local);
        Append(meta,sizeof meta);
    }
    h[4]=Section("VTXL");
    for (U i=0;i<vertices;++i) {
        float values[16];
        for (auto& v:values) v=rng.Value()/1024.f;
        if (seed%13==0) values[2]=values[1]=values[0]=i%2 ? -0.f : 0.f;
        unsigned char ids[4];
        for (auto& id:ids) id=static_cast<unsigned char>(rng.Next()%bones);
        Append(values,sizeof values);
        Append(ids,sizeof ids);
    }
    h[7]=Section("TRIS");
    for (U i=2;i<vertices;++i) {
        uint16_t tri[]={0,uint16_t(i-1),uint16_t(i)};
        Append(tri,sizeof tri);
    }
    if (version>5) {
        h[5]=Section("XTRA");
        for (U i=0;i<vertices;++i) {
            unsigned char weights[4]{};
            U lanes=seed%4+1;
            for (U j=0;j<lanes;++j)
                weights[j]=i && j && (rng.Next()&1) ? 0 : static_cast<unsigned char>(1+rng.Next()%255);
            Append(weights,4);
        }
        h[12]=Section("MATS");
        h[13]=1+rng.Next()%3;
        for (U i=0;i<h[13];++i) {
            U material[]={names[i%bones],indices/3,0,0,vertices};
            Append(material,sizeof material);
        }
    }
    std::memcpy(file.data(),h,sizeof h);
}

inline void Words(const void* data,size_t bytes) {
    for (size_t i=0;i<bytes;i+=4) floats::Print(Get(static_cast<const char*>(data)+i));
}
template<class Driver> void Trace(Driver& d,const std::string& path) {
    Check(d.Load(path));
    std::printf("%s ",path.c_str());
    d.Summary();
    std::puts("");
    Check(d.Find(nullptr)==-1 && d.Find("invalid missing name")==-1);
    const U count=Get(file.data()+44);
    for (int i=-1;i<int(count);++i) {
        if (i>=0) d.Bone(U(i));
        auto children=d.Children(i);
        std::printf("c%u ",unsigned(children.size()));
        for (int child:children) std::printf("%d ",child);
        std::puts("");
    }
    d.Drop();
}

template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    file.clear();
    Check(!d.Load("missing.scm"));
    file.assign(55,0);
    Check(!d.Load("short.scm"));
    if (argc>1 && std::string(argv[1])=="--input") {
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
            Trace(d,name);
            ++trial;
        }
        Check(std::feof(stdin));
        return 0;
    }
    U n=argc>1 ? U(std::atoi(argv[1])) : 512;
    for (trial=0;trial<n;++trial) {
        Generate(trial);
        Trace(d,"/test/mesh-"+std::to_string(trial)+".scm");
    }
    return 0;
}
} // namespace scmtest
