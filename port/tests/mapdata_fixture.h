#pragma once
#include "float_fixture.h"
#include "stored_bdf.h"
#include "../include/gpg/Rect.h"
#include "../include/gpg/Geometry.h"
#include <fcntl.h>
#include <io.h>

namespace mapdata {
using U=std::uint32_t;
using floats::Print;
using floats::Bits;
using gpg::Rect2i;
using gpg::Vector3;
inline void Check(bool ok) { if (!ok) std::abort(); }

struct Reader : BaseIO {
    Bytes data;
    std::size_t offset=0;
    void* Alloc(std::size_t n) override { return std::malloc(n); }
    void Free(void* p) override { std::free(p); }
    void* AllocSection(unsigned,unsigned n) override { return Alloc(n); }
    void FreeSection(unsigned,void* p) override { Free(p); }
    void* Open(const char*) override { offset=0; return this; }
    void Close(void*) override {}
    bool Read(void*,void* p,unsigned n) override {
        if (n>data.size()-offset) return false;
        std::memcpy(p,data.data()+offset,n);
        offset+=n;
        return true;
    }
    bool Input() {
        U length;
        if (std::fread(&length,sizeof length,1,stdin)!=1) return false;
        Check(length && length<=128u<<20);
        data.resize(length);
        Check(std::fread(data.data(),1,length,stdin)==length);
        return true;
    }
    void Pack(const Bytes& raw,std::initializer_list<U> pointers) {
        data.assign(64,0);
        std::memcpy(data.data(),"MFDB",4);
        Put(data,4,7);
        Put(data,24,U(pointers.size()));
        Put(data,28,1);
        unsigned i=32;
        for (auto p:pointers) { Put(data,i,p); i+=4; }
        AppendStoredBody(data,raw);
    }
};

inline void Generate(Reader& field,Reader& info,U i) {
    floats::Random rng{0x626fb0+i};
    U x=2u<<(rng.Next()%5),z=2u<<(rng.Next()%5);
    U n=(x+1)*(z+1),version=1+i%2;
    Bytes raw(28+n*2+x*z);
    for (auto& b:raw) b=std::uint8_t(rng.Next());
    Put(raw,0,version);
    Put(raw,4,x+1);
    Put(raw,8,z+1);
    Put(raw,12,n);
    Put(raw,16,28);
    Put(raw,20,x*z);
    Put(raw,24,28+n*2);
    if (version==1) field.Pack(raw,{16});
    else field.Pack(raw,{16,24});
    Bytes settings(512);
    Put(settings,0x30,i%3 ? 0u : 257u);
    for (unsigned j=0;j<5;++j) Put(settings,0xd8+4*j,Bits(rng.Value()));
    info.Pack(settings,{});
}

inline std::uint64_t Digest(const void* data,std::size_t bytes) {
    std::uint64_t value=14695981039346656037ull;
    auto p=static_cast<const std::uint8_t*>(data);
    while (bytes--) value=(value^*p++)*1099511628211ull;
    return value;
}

template<class Map> void Test(File& field,File& info,bool real) {
    Map m(field,info);
    int w=m.Width(),h=m.Height();
    Print(w);
    Print(h);
    m.Describe();
    m.Digests();
    floats::Random rng{0x627700};
    for (unsigned i=0;i<(real ? 512u : 32u);++i) {
        int x=int(rng.Next()%(w+2))-1,z=int(rng.Next()%(h+2))-1;
        int x1=int(rng.Next()%(w+2)),z1=int(rng.Next()%(h+2));
        if (!i) { x=z=-1; x1=w+2; z1=h+2; }
        if (i==1) { x=0; z=0; x1=w-1; z1=h-1; }
        if (i==2) { x=w; z=h; }
        if (i==3) { x=INT32_MIN; z=INT32_MAX; }
        Print(U(m.Area({x,z,x1,z1})));
        Print(m.Area());
        Print(m.Get(x,z));
        Print(m.Blocked(x,z));
        if (!real) m.Set(x,z,std::uint8_t(rng.Next()));
        Print(m.Get(x,z));
        Vector3 p{float(rng.Next()%(w*32))/32,200+rng.Value(),float(rng.Next()%(h*32))/32};
        m.Probe(p,rng.Value());
    }
    if (!real) {
        Map copy(m);
        copy.Describe();
        copy.Digests();
        m.Set(0,0,std::uint8_t(m.Get(0,0)+1));
        Print(copy.Get(0,0));
        Print(m.Get(0,0));
    }
    std::putchar('\n');
}

template<class Map> int Run(int argc,char** argv) {
    bool real=argc>1 && !std::strcmp(argv[1],"--maps");
    if (real) _setmode(_fileno(stdin),_O_BINARY);
    unsigned count=argc>1 ? unsigned(std::atoi(argv[1])) : 128;
    Reader field,info;
    for (U i=0;real || i<count;++i) {
        if (real) {
            if (!field.Input()) break;
            Check(info.Input());
        } else Generate(field,info,i);
        File f(field),s(info);
        std::int64_t ticks=0;
        unsigned bytes=0;
        Check(!f.Load("field",ticks,bytes) && !s.Load("info",ticks,bytes));
        Test<Map>(f,s,real);
        if (real) std::fflush(stdout);
    }
    return 0;
}
} // namespace mapdata
