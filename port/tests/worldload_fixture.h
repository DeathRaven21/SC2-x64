#pragma once
#include "mapdata_fixture.h"
#include "terraintypes_fixture.h"

namespace worldload {
using namespace mapdata;
inline Reader field,collision;
inline U opened;
inline constexpr char fieldPath[]="map.hfield.win.bdf";
inline constexpr char collisionPath[]="collision";
struct Input : BaseIO {
    void* Alloc(std::size_t n) override { return std::malloc(n); }
    void Free(void* p) override { std::free(p); }
    void* AllocSection(unsigned,unsigned n) override { return Alloc(n); }
    void FreeSection(unsigned,void* p) override { Free(p); }
    void* Open(const char* name) override {
        auto* source=!std::strcmp(name,fieldPath)?&field:
                     !std::strcmp(name,collisionPath)?&collision:nullptr;
        opened=opened*10+(source==&field?1:source==&collision?2:3);
        return source?source->Open(name):nullptr;
    }
    void Close(void*) override {}
    bool Read(void* source,void* out,unsigned count) override {
        return static_cast<Reader*>(source)->Read(source,out,count);
    }
};

inline void Info(Reader& settings,U trial) {
    Bytes b(576,0);
    floats::Random rng{0xa95a80+trial};
    Put(b,0,17);
    for (U i=4;i<512;i+=4) Put(b,i,Bits(rng.Value()));
    Put(b,0x30,trial%3==0?0x100:0);
    Put(b,0xf4,trial%3==0?~0u:512u);
    if (trial%3==1) std::strcpy(reinterpret_cast<char*>(b.data()+512),"/environment/Sky.dds");
    settings.Pack(b,{0xf4});
}

inline void Collision(U trial,U bad=0) {
    constexpr U vertices=24,indices=60,tree=72,node=180;
    Bytes b(236,0);
    Put(b,0,bad==1?2:1);
    Put(b,4,3);Put(b,8,vertices);
    Put(b,12,3);Put(b,16,indices);
    Put(b,20,trial%6==2?~0u:tree);
    float elevation=float(1300+trial%80);
    for (U i=0;i<3;++i) {
        Put(b,vertices+12*i,Bits(i==1?500.f:-5.f));
        Put(b,vertices+12*i+4,Bits(elevation));
        Put(b,vertices+12*i+8,Bits(i==2?500.f:-5.f));
        Put(b,indices+4*i,i);
    }
    Put(b,tree,200);Put(b,tree+4,30);Put(b,tree+8,Bits(200));
    Put(b,tree+32,node);
    Put(b,node,Bits(-5));Put(b,node+4,Bits(elevation-1));Put(b,node+8,Bits(-5));
    Put(b,node+12,Bits(500));Put(b,node+16,Bits(elevation+1));Put(b,node+20,Bits(500));
    Put(b,node+24,1);Put(b,node+28,1);Put(b,node+36,2);Put(b,node+44,1);
    Put(b,node+48,~0u);Put(b,node+52,~0u);
    if (bad==2) Put(b,node+48,node);
    if (bad==3) Put(b,indices+4,3);
    if (bad==4) Put(b,tree+16,4);
    if (bad==5) Put(b,4,~0u);
    if (bad==6) Put(b,node+44,~0u);
    collision.Pack(b,{8,16,20,tree+32,node+48,node+52});
}

inline void TextureRequest(const char* path) {
    Print(Digest(path,std::strlen(path)));
}

template<class Driver>
void Load(Driver& host,Reader& settings,const char* h,const char* c,bool expected) {
    File info(settings);
    std::int64_t ticks=0;
    U bytes=0;
    Check(!info.Load("info",ticks,bytes));
    opened=0;
    bool ok=host.Load(info,h,c);
    Print(U(ok));Print(opened);
    Expect(ok==expected);
    host.Trace(ok);
}

template<class Driver> int Run(int argc,char** argv) {
    const bool real=argc>1 && !std::strcmp(argv[1],"--maps");
    if (real) _setmode(_fileno(stdin),_O_BINARY);
    U count=argc>1?U(std::atoi(argv[1])):256;
    auto dir="tmp_worldload_"+std::to_string(_getpid());
    const auto path=dir+"/TerrainTypes.lua";
    Expect(!_mkdir(dir.c_str()));
    auto script=terrainlua::Script(42);
    disk_fixture::Save(path.c_str(),disk_fixture::Bytes(script.begin(),script.end()));
    {
        Driver host(dir.c_str());
        Reader settings;
        for (U i=0;real || i<count;++i) {
            if (real) {
                if (!field.Input()) break;
                Check(settings.Input() && collision.Input());
            } else {
                Generate(field,settings,i);
                Info(settings,i);
                Collision(i);
            }
            Print(i);
            Load(host,settings,fieldPath,real || i%5?collisionPath:"",true);
            if (!real) {
                Info(settings,i+1);
                Load(host,settings,"","",true);
                switch (i%5) {
                case 0:Load(host,settings,"missing","",false);break;
                case 1:Load(host,settings,fieldPath,"missing",false);break;
                case 2:
                    field.Pack(Bytes(28,0),{});
                    Load(host,settings,fieldPath,"",false);
                    break;
                case 3:
                    Collision(i,1);
                    Load(host,settings,fieldPath,collisionPath,false);
                    break;
                default:Load(host,settings,fieldPath,"",true);break;
                }
                host.Blank(4<<(i%4),4<<((i/4)%4));
                host.Trace(true);
            }
            std::putchar('\n');
            if (real) std::fflush(stdout);
        }
    }
    Expect(!std::remove(path.c_str()));
    Expect(!_rmdir(dir.c_str()));
    return 0;
}
} // namespace worldload
