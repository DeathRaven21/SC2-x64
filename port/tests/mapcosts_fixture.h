#pragma once
#include "map_bdf.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <io.h>
#include <string>

namespace mapcosts {
using U=std::uint32_t;
inline void Require(bool ok) { if (!ok) std::abort(); }
inline U Bits(float f) { U n;std::memcpy(&n,&f,4);return n; }
inline constexpr const char* source="/maps/Graph_3/Graph_3.scmap";
using mapbdf::Reader;
using mapbdf::mounted;
using mapbdf::payload;
inline std::string Virtual(const char* name) {
    Require(!std::strcmp(name,"/maps/Graph_3/Graph_3.costs.bdf"));
    return mounted ? "entry.win.bdf":"";
}

struct Case {
    U w=0,h=0,hasWater=0;
    float elevation=0;
    std::vector<std::uint16_t> heights;

    void Generate(U i,unsigned invalid=0) {
        w=16+6*(i%11);
        h=16+3*(i%15);
        hasWater=i%5!=0;
        elevation=2;
        heights.assign((w+1)*(h+1),500);
        heights[0]=0;
        heights[(h-1)*(w+1)+1]=0;
        heights[2*w]=0;
        if (i%4==1) heights[(h-2)*(w+1)+w-2]=256;
        if (i%4==2) heights[w+2]=255;
        if (i%4==3) heights[w+2]=257;
        BuildPayload(i,invalid,false);
    }
    void GenerateFlat(U side) {
        Require(side==256 || side==512);
        w=h=side;
        hasWater=0;
        elevation=0;
        heights.assign((side+1)*(side+1),0);
        BuildPayload(30,0,true);
    }
    void BuildPayload(U i,unsigned invalid,bool flat) {
        mounted=i%17!=0;
        U count=3+2*(i%3);
        Bytes raw(12+28*count);
        std::vector<U> slots;
        auto pointer=[&](U target,U p) { slots.push_back(target);Put(raw,target,p); };
        Put(raw,0,i%11 ? 2:1);Put(raw,4,count);pointer(8,12);
        for (U j=0;j<count;++j) {
            U p=12+28*j;
            Put(raw,p,count-j);
            for (U k:{4u,12u}) {
                Put(raw,p+k,w*h);
                pointer(p+k+4,U(raw.size()));
                if (flat) raw.insert(raw.end(),w*h,1);
                else for (U t=0;t<w*h;++t) raw.push_back(std::uint8_t(t*17+j*9+i*i+k));
                while (raw.size()%4) raw.push_back(0);
            }
        }
        if (invalid==1) Put(raw,4,257);
        if (invalid==2) Put(raw,16,w*h-1);
        if (invalid==3) Put(raw,28,U(raw.size()-3));
        if (invalid==4) slots.pop_back();
        payload.assign(32+((4*U(slots.size()+1)+31)&~31u),0);
        std::memcpy(payload.data(),"MFDB",4);
        Put(payload,4,7);Put(payload,24,U(slots.size()));Put(payload,28,1);
        for (U i=0;i<slots.size();++i) Put(payload,32+4*i,slots[i]);
        AppendStoredBody(payload,raw);
        if (i%23==0) payload[0]='X';
    }

    bool Read() {
        if (!std::fread(&w,4,1,stdin)) return false;
        Require(std::fread(&h,4,1,stdin)==1 && w>=4 && w<=4096 && h>=4 && h<=4096);
        Require(std::fread(&hasWater,4,1,stdin)==1 && std::fread(&elevation,4,1,stdin)==1);
        heights.resize((w+1)*(h+1));
        Require(std::fread(heights.data(),2,heights.size(),stdin)==heights.size());
        U bytes;
        Require(std::fread(&bytes,4,1,stdin)==1 && bytes && bytes<=(64u<<20));
        mounted=true;payload.resize(bytes);
        Require(std::fread(payload.data(),1,bytes,stdin)==bytes);
        return true;
    }

    void CheckBits(U* p,U words,U width,U height,U stride) const {
        Require(width==w && height==h && stride==(w+31)/32 && words==h*stride);
        for (U i=0;i<words;++i) Require(!p[i]);
    }
    void Layer(const std::uint8_t* data,U width,U height) const {
        Require(width==w && height==h);
        static U table[256]{};
        if (!table[1]) {
            for (U i=0;i<256;++i) {
                U x=i;
                for (int j=0;j<8;++j) x=(x>>1)^((x&1)?0xedb88320u:0u);
                table[i]=x;
            }
        }
        U crc=~0u;
        for (U j=0;j<w*h;++j) crc=table[(crc^data[j])&255]^(crc>>8);
        std::printf(" %08x",~crc);
    }
};

template<class Driver> int Run(int argc,char** argv) {
    Driver host;
    Case data;
    if (argc>1 && !std::strcmp(argv[1],"--maps")) {
        _setmode(_fileno(stdin),_O_BINARY);
        while (data.Read()) {
            host.Sample(data);
            std::fflush(stdout);
        }
        return 0;
    }
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) { data.Generate(i);host.Sample(data); }
    return 0;
}
} // namespace mapcosts
