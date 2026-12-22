#pragma once
#include "worldload_fixture.h"
#include "mapprops_fixture.h"

namespace wldmap {
using namespace mapdata;
inline void Verify(bool ok,unsigned line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"wldmap at %u\n",line); std::abort(); }
}
inline void Text(const std::string& text) { Print(Digest(text.data(),text.size())); }
inline Reader info,objects,terrain,decals;
inline bool withGeometry;
inline bool unavailable;
inline unsigned opened;
struct Input : BaseIO {
    void* Alloc(std::size_t n) override { return std::malloc(n); }
    void Free(void* p) override { std::free(p); }
    void* AllocSection(unsigned,unsigned n) override { return Alloc(n); }
    void FreeSection(unsigned,void* p) override { Free(p); }
    void* Open(const char* name) override {
        auto* source=std::strstr(name,".info.")?&info:
                     std::strstr(name,".hfield.")?&worldload::field:
                     std::strstr(name,".collision2.")?&worldload::collision:
                     std::strstr(name,".mapobjs.")?&objects:
                     !withGeometry ? nullptr:std::strstr(name,".terrain.")?&terrain:
                     std::strstr(name,".decals.")?&decals:nullptr;
        opened=opened*10+(source==&info?1:source==&worldload::field?2:
                          source==&worldload::collision?3:source==&objects?4:source==&decals?6:5);
        if (!source || unavailable) return nullptr;
        return source->Open(name);
    }
    void Close(void*) override {}
    bool Read(void* source,void* out,unsigned count) override {
        return static_cast<Reader*>(source)->Read(source,out,count);
    }
};
inline void GenerateInfo(U trial) {
    Bytes data(896,0);
    floats::Random rng{0xa854d0+trial};
    Put(data,0,17);
    for (U offset=4;offset<512;offset+=4) Put(data,offset,Bits(rng.Value()));
    for (U offset:{0x30,0x164,0x180,0x1c0}) Put(data,offset,(trial+offset/4)%2);
    Put(data,0x174,2);Put(data,0x188,4);Put(data,0x190,Bits(.8f));Put(data,0x1a0,3);
    if (trial%6==0) Put(data,0x178,0x7f800041);
    if (trial%5==0) Put(data,0x1bc,0xff800007);
    const char* names[]{"/textures/environment/level.dds","/sky/dark.dds",
                        "/light/ramp.dds","/luts/sight.dds","/luts/fog.dds"};
    for (U j=0;j<5;++j) {
        U offset=512+j*64;
        Put(data,0xf0+4*j,offset);
        if ((trial+j)%3) std::strcpy(reinterpret_cast<char*>(data.data()+offset),names[j]);
    }
    info.Pack(data,{0xf0,0xf4,0xf8,0xfc,0x100});
}
inline void GenerateRecords(U trial) {
    std::vector<mapprops::Record> records(trial%16);
    for (U j=0;j<records.size();++j) {
        auto& item=records[j];
        item.name=j%2?"/props/land/Tree_prop.bp":"stone";
        item.pose[4]=float(j);
        item.pose[6]=float(trial)*.25f;
        item.scale=.25f+float(j&3);
        item.flags=j&1;
    }
    objects.data=mapprops::Build(records);
}
template<class Host>
int Run(int argc,char** argv) {
    withGeometry=argc>1 && !std::strcmp(argv[1],"--world");
    bool real=withGeometry || (argc>1 && !std::strcmp(argv[1],"--maps"));
    if (real) _setmode(_fileno(stdin),_O_BINARY);
    U count=argc>1 ? U(std::atoi(argv[1])):256;
    auto dir="tmp_wldmap_"+std::to_string(_getpid());
    Verify(!_mkdir(dir.c_str()));
    auto script=terrainlua::Script(42);
    std::vector<std::string> files;
    auto save=[&](const char* path,const std::string& data) {
        files.push_back(dir+"/"+path);
        disk_fixture::Save(files.back().c_str(),disk_fixture::Bytes(data.begin(),data.end()));
    };
    save("TerrainTypes.lua",script);
    if (withGeometry) {
        save("level.terrain.bdf","x");
        save("level.decals.bdf","x");
    }
    for (auto* path:{"level.info.bdf","level.hfield.bdf","level.collision2.bdf",
                     "level.mapobjs.bdf","empty.info.bdf","empty.hfield.bdf",
                     "broken.info.bdf","broken.hfield.bdf","broken.terrain.bdf"}) save(path,"x");
    {
        Host host(dir.c_str());
        for (U i=0;real || i<count;++i) {
            if (real) {
                if (!worldload::field.Input()) break;
                Verify(info.Input() && worldload::collision.Input() && objects.Input());
                if (withGeometry) Verify(terrain.Input() && decals.Input());
            } else {
                Generate(worldload::field,info,i);
                GenerateInfo(i);
                worldload::Collision(i);
                GenerateRecords(i);
            }
            opened=0;
            Print(i);
            host.Begin(real?0:i);
            Verify(!host.Props("/maps/missing.scmap"));
            const char* name=real || (i%3) ? "/maps/level.scmap":"/maps/empty.scmap";
            Verify(host.Load(name));
            Verify(host.Props(name));
            host.Trace();
            host.Retain();
            if (!real) {
                Verify(!host.Load("/maps/missing.scmap"));
                GenerateInfo(i+5);
                host.Notify(2,false);
                host.Notify(3,true);
                host.Notify(3,false);
                host.Trace();
                unavailable=true;
                Verify(!host.Reload());
                unavailable=false;
                Bytes wrong(512,0);
                info.Pack(wrong,{});
                Verify(!host.Reload());
                Verify(!host.Props(name));
                host.Trace();
                GenerateInfo(i);
                Verify(!host.Load("/maps/broken.scmap"));
                Verify(!host.Load("/maps/missing.scmap"));
            }
            host.End();
            Print(opened);
            std::putchar('\n');
            if (real) std::fflush(stdout);
        }
    }
    for (auto& path:files) Verify(!std::remove(path.c_str()));
    Verify(!_rmdir(dir.c_str()));
    return 0;
}
} // namespace wldmap
