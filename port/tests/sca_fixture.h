#pragma once
#include "float_fixture.h"
#include <fcntl.h>
#include <io.h>
#include <string>
#include <vector>

namespace scatest {
using U=uint32_t;
inline U trial=0;
inline void Check(bool ok,unsigned line=__builtin_LINE(),const char* file=__builtin_FILE()) {
    if (!ok) {
        std::fprintf(stderr,"%s:%u trial %u\n",file,line,trial);
        std::abort();
    }
}
using Data=std::vector<char>;
inline Data file;
inline U Word(const char* p) { U value; std::memcpy(&value,p,4); return value; }
inline void Put(char* p,U v) { std::memcpy(p,&v,4); }
inline void Push(U value) {
    auto pos=file.size();
    file.resize(pos+4);
    Put(file.data()+pos,value);
}
inline void Tag(const char* name) {
    file.resize(((file.size()+35)/32)*32-4,char(0xbb));
    Push(Word(name));
}
inline void Generate(U seed) {
    floats::Random source{seed+0x5d9e90};
    U versions[]={3,4,5,7,8,101,101,101,101};
    auto version=versions[seed%9],frames=3+source.Next()%23,bones=1+source.Next()%7;
    file.assign(36,char(0));
    Tag("NAME");
    U names=U(file.size());
    for (U i=0;i<bones;++i) {
        auto bone="joint-"+std::to_string(i);
        file.insert(file.end(),bone.begin(),bone.end());
        file.push_back(0);
    }
    Tag("LINK");
    U links=U(file.size());
    for (U i=0;i<bones;++i) Push(i-1);
    Tag("DATA");
    U data=U(file.size());
    for (U i=0;i<7;++i) Push(source.Next());
    if (version<=100) {
        for (U i=0;i<frames;++i) {
            Push(floats::Bits(float(i)));
            Push(i&3);
            for (U j=0;j<bones*7;++j) Push(source.Next());
        }
    } else {
        for (U i=0;i<bones;++i) {
            U n=2+source.Next()%(frames-1);
            Push(n);
            for (U j=0;j<n;++j) {
                Push(floats::Bits(float(j*(frames-1))/float(n-1)));
                for (U k=0;k<7;++k) Push(source.Next());
            }
        }
    }
    U header[]={Word("ANIM"),version,frames,floats::Bits(float(frames-1)),bones,names,links,data,8+28*bones};
    std::memcpy(file.data(),header,sizeof header);
}

struct Digest {
    uint64_t value=14695981039346656037ull;
    void Add(const void* p,size_t size) {
        auto* s=static_cast<const unsigned char*>(p);
        for (size_t i=0;i<size;++i) value=(value^s[i])*1099511628211ull;
    }
};

template<class D> void Trace(D& d,const std::string& name,bool validTracks,bool raw) {
    Check(d.Load(name));
    auto* bytes=d.Bytes();
    Check(bytes && d.Size()==file.size());
    U version=Word(bytes+4),frames=Word(bytes+8),bones=Word(bytes+16);
    U names=Word(bytes+20),links=Word(bytes+24),data=Word(bytes+28);
    Check(names<file.size() && uint64_t(links)+4ull*bones<=file.size() && data+28ull<=file.size());
    Digest digest;
    digest.Add(bytes,file.size());
    const char* boneName=bytes+names;
    for (U i=0;i<bones;++i) {
        Check(boneName<bytes+links);
        auto* end=static_cast<const char*>(std::memchr(boneName,0,bytes+links-boneName));
        Check(end && !std::strcmp(d.Name(i),boneName));
        Check(U(d.Parent(i))==Word(bytes+links+4*i));
        boneName=end+1;
    }
    d.Root(digest);
    if (version<=100) {
        Check(data+28ull+frames*(8ull+28ull*bones)<=file.size());
        for (U i=0;i<frames;++i)
            for (U j=0;j<bones;++j) d.Dense(digest,i,j);
    } else if (validTracks) {
        size_t cursor=data+28;
        for (U i=0;i<bones;++i) {
            Check(cursor+4<=file.size());
            U n=Word(bytes+cursor);
            cursor+=4;
            Check(n>=2 && cursor+32ull*n<=file.size());
            auto key=[&](U k) { return floats::FromBits(Word(bytes+cursor+32*k)); };
            for (float t:{-1.f,key(0),key(n/2),key(n-1),key(n-1)*0.75f,floats::FromBits(0x7fc00001)})
                d.Keys(digest,i,t,bytes+cursor,n);
            if (!i) d.Keys(digest,-1,key(1),bytes+cursor,n);
            cursor+=32*n;
        }
    } else d.Invalid();
    std::printf("%s %u %u %u %u ",name.c_str(),version,frames,bones,validTracks);
    floats::Print(digest.value);
    std::puts("");
    // The optional supplied-data test also compares the entire loaded image.
    if (raw) Check(std::fwrite(bytes,1,file.size(),stdout)==file.size());
    d.Drop();
}

template<class D> int Cases(int argc,char** argv) {
    D d;
    file.clear();
    Check(!d.Load("missing.sca"));
    if (argc>1 && std::string(argv[1])=="--input") {
        _setmode(_fileno(stdin),_O_BINARY);
        _setmode(_fileno(stdout),_O_BINARY);
        U h[3]{};
        while (std::fread(h,sizeof h,1,stdin)) {
            Check(h[0] && h[0]<4096 && h[1]>=36 && h[1]<=(32u<<20));
            std::string name(h[0],0);
            file.resize(h[1]);
            Check(std::fread(name.data(),1,h[0],stdin)==h[0]);
            Check(std::fread(file.data(),1,h[1],stdin)==h[1]);
            Check(Word(file.data())==Word("ANIM") && Word(file.data()+4)>=5);
            Trace(d,name,h[2]!=0,true);
            ++trial;
        }
        Check(std::feof(stdin));
        return 0;
    }
    U n=argc>1 ? U(std::atoi(argv[1])) : 512;
    for (trial=0;trial<n;++trial) {
        Generate(trial);
        Trace(d,"/test/clip-"+std::to_string(trial)+".sca",Word(file.data()+4)>100,false);
    }
    return 0;
}
} // namespace scatest
