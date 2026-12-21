#pragma once
#include "map_bdf.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <io.h>
#include <string>

namespace mapmarkers {
using U=std::uint32_t;
inline void Require(bool ok) { if (!ok) std::abort(); }
inline U Bits(float f) { U n;std::memcpy(&n,&f,4);return n; }
inline constexpr const char* source="/maps/Graph_3/Graph_3.scmap";
using mapbdf::Reader;
using mapbdf::mounted;
using mapbdf::payload;
inline std::string Virtual(const char* name) {
    Require(!std::strcmp(name,"/maps/Graph_3/Graph_3.mapobjs.bdf"));
    return mounted ? "entry.win.bdf":"";
}
struct Digest {
    std::uint64_t h=14695981039346656037ull;
    unsigned labels=0,all=0,endpoints=0,graphs=0,nodes=0,edges=0;
    void Byte(std::uint8_t n) { h=(h^n)*1099511628211ull; }
    void Word(U n) { for (U i=0;i<32;i+=8) Byte(std::uint8_t(n>>i)); }
    void Name(const char* name) {
        ++labels;
        do { Byte(std::uint8_t(*name)); } while (*name++);
    }
    void Position(float x,float y,float z) { Word(Bits(x));Word(Bits(y));Word(Bits(z)); }
    void List(U type,U count) {
        Word(type);Word(count);
        if (type==10) all=count;
        if (type==8) endpoints=count;
    }
    void Finish() {
        std::printf("%u %u %u %u %u %u %016llx\n",all,endpoints,graphs,nodes,edges,labels,
                    static_cast<unsigned long long>(h));
    }
};

inline void Generate(U id,unsigned invalid=0) {
    mounted=id%17!=0;
    U count=id%13==0 ? 0 : 3+id%24;
    U graphs=count ? 1+id%5:0;
    U start=28+count*36;
    Bytes raw(start+graphs*12);
    Put(raw,0,id%11 ? 4:3);
    Put(raw,12,count);Put(raw,20,graphs);
    std::vector<U> slots;
    auto pointer=[&](U target,U p) { slots.push_back(target);Put(raw,target,p); };
    auto text=[&](U target,const std::string& s) {
        pointer(target,U(raw.size()));
        raw.insert(raw.end(),s.begin(),s.end());raw.push_back(0);
        while (raw.size()%4) raw.push_back(0);
    };
    if (count) pointer(16,28);
    for (U i=0;i<count;++i) {
        U p=28+i*36;
        text(p,std::string(id%3?"Node":"A long marker label ") + std::to_string(id%7 ? i:i%3));
        Put(raw,p+20,Bits(float(i)/3));Put(raw,p+24,Bits(-float(id)/17));
        Put(raw,p+28,Bits(float(id+4*i)/15));
    }
    if (graphs) pointer(24,start);
    for (U i=0;i<graphs;++i) {
        U p=start+12*i,n=(id+11*i)%32;
        text(p,i==0?"LandGraph":i==1?"NavalGraph":i==2?"LandGraph":"A graph with a longer title");
        Put(raw,p+4,n);
        if (!n) continue;
        U edges=U(raw.size());
        pointer(p+8,edges);
        raw.resize(edges+8*n);
        for (U k=0;k<n;++k) {
            Put(raw,edges+8*k,(k*5+id)%count);
            Put(raw,edges+8*k+4,(i+3*k)%count);
        }
    }
    if (invalid==1) Put(raw,start+4,0x7fffffffu);
    if (invalid==2) {
        U edge;std::memcpy(&edge,&raw[start+8],4);Put(raw,edge+4,count);
    }
    if (invalid==3) {
        Put(raw,28,U(raw.size()));raw.insert(raw.end(),{'b','a','d'});
    }
    if (invalid==4) Put(raw,12,0x7fffffffu);
    std::sort(slots.begin(),slots.end());
    payload.assign(32+((4*U(slots.size()+1)+31)&~31u),0);
    std::memcpy(payload.data(),"MFDB",4);
    Put(payload,4,7);Put(payload,24,U(slots.size()));Put(payload,28,1);
    for (U i=0;i<slots.size();++i) Put(payload,32+4*i,slots[i]);
    AppendStoredBody(payload,raw);
    if (id%23==0) payload[0]='X';
}

template<class Driver> int Run(int argc,char** argv) {
    Driver host;
    auto sample=[&]() { Digest digest;host.Sample(digest);digest.Finish(); };
    if (argc>1 && !std::strcmp(argv[1],"--maps")) {
        mounted=true;
        _setmode(_fileno(stdin),_O_BINARY);
        U length;
        while (std::fread(&length,4,1,stdin)==1) {
            Require(length && length<=(64u<<20));
            payload.resize(length);
            Require(std::fread(payload.data(),1,length,stdin)==length);
            sample();
            std::fflush(stdout);
        }
        return 0;
    }
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) { Generate(i);sample(); }
    return 0;
}
} // namespace mapmarkers
