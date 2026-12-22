#include "bdf.h"
#include "height_map.h"
#include "vfs.h"
#include "script_state.h"
#include "../worldload_fixture.h"

namespace worldload {
using bvser32::Word;
struct Original {
    script32::State state;
    vfs32::Vfs files{{},"."};
    Input input;
    U self=Call(0xa970c0);
    U previousIO=Word(0x1527ca0);
    explicit Original(const char* dir) {
        files.Add(dir,"/lua/common",true);
        Word(0x1527ca0)=Word(P(&input));
    }
    ~Original() {
        Call(0xa96f00,{0,self},{1});
        Word(0x1527ca0)=previousIO;
    }
    bool Load(const File& info,const char* h,const char* c) {
        stats32::Text fieldName{},geometryName{};
        stats32::Init(fieldName,h);
        stats32::Init(geometryName,c);
        U task=0;
        bool ok=Call(0xa95a80,{0,self},{P(info.Data(0)),P(state.wrapper),P(&task),
                                       P(&fieldName),P(&geometryName)})&255;
        Call(0x4034a0,{0,P(&geometryName)});
        Call(0x4034a0,{0,P(&fieldName)});
        Expect(state.Top()==0);
        return ok;
    }
    static inline U resources=0;
    static U __thiscall Resources(U*) { return P(&resources); }
    static U* __thiscall Texture(U*,U* out,const char* path,U watcher,U fallback) {
        Check(!watcher && (fallback&255));
        TextureRequest(path);
        out[0]=out[1]=0;
        return out;
    }
    void Blank(int width,int height) {
        U ops[15]{},pool[11]{};
        resources=P(pool);
        U previous=Word(0x18f9760);
        auto& enabled=*reinterpret_cast<unsigned char*>(0x1937314);
        auto old=enabled;
        enabled=1;
        ops[14]=P(reinterpret_cast<void*>(Resources));
        pool[10]=P(reinterpret_cast<void*>(Texture));
        Word(0x18f9760)=P(ops);
        stats32::Text name{},path{};
        stats32::Init(name,"old");
        stats32::Init(path,"old.dds");
        Call(0xa95170,{0,self},{P(&name),P(&path)});
        Call(0x4034a0,{0,P(&name)});
        Call(0x4034a0,{0,P(&path)});
        Check(Call(0xa96470,{0,self},{U(width),U(height),P(state.wrapper)})&255);
        Word(0x18f9760)=previous;
        resources=0;
        enabled=old;
        struct Pair { stats32::Text name,path; };
        stats32::Vector<Pair> table{};
        Call(0xa95360,{0,self},{P(&table)});
        Check(table.end==table.begin+1 && !std::strcmp(table.begin->name.c_str(),"<default>"));
        TextureRequest(table.begin->path.c_str());
        Call(0xa97870,{P(&table)});
        Call(0xbbc8a0,{},{P(table.begin)});
        Print(*reinterpret_cast<gpg::Vector4*>(self+0xa4));
        Print(*reinterpret_cast<gpg::Vector4*>(self+0xb4));
        Print(Word(self+0xc4));
        using Parameters=float[9];
        Print(*reinterpret_cast<Parameters*>(self+0xc8));
        Print(*reinterpret_cast<Parameters*>(self+0xec));
    }
    void Trace(bool ready) const {
        U map=Word(self+4);
        auto& heights=*reinterpret_cast<terrain32::Map*>(Word(map));
        Print(heights.Width());Print(heights.Height());
        Print(Digest(heights.Data(),std::size_t(heights.Width())*heights.Height()*2));
        Print(Digest(reinterpret_cast<void*>(Word(map+0x1428)),Word(map+0x142c)*Word(map+0x1430)));
        Print((Word(map+28)-Word(map+24))/20);
        Print(Call(0x627800,{0,map,0,0,0})&255);
        if (!ready) return;
        Expect(Call(0xa94b10,{map})==map+0x1568);
        for (int i=1;i<=heights.LevelCount();++i) {
            const auto& s=heights.GetLevel(i);
            Print(Digest(s.ranges,std::size_t(s.width)*s.height*4));
            Print(Digest(s.errors,std::size_t(s.errorWidth)*s.errorHeight*2));
        }
        Print(*reinterpret_cast<gpg::AxisAlignedBox*>(self+0x28));
        Print(Word(self+0x40));
        auto* texture=reinterpret_cast<stats32::Text*>(self+0x50);
        Print(Digest(texture->c_str(),texture->size));
        gpg::Vector3 sun{};
        Call(0xa968d0,{0,self},{P(&sun)});
        Print(sun);
        Print(CallSSE(0x5e4030,{map}));
        for (gpg::Vector3 p: {gpg::Vector3{.5f,810,.5f},{(heights.Width()-1)*.33f,734,(heights.Height()-1)*.41f}})
            Print(CallSSE(0x6275f0,{P(&p),map}));
    }
};
} // namespace worldload

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    for (unsigned f:{0x10671e0,0x106c0c0,0x106c0a0}) Call(f);
    int result=worldload::Run<worldload::Original>(argc,argv);
    disk32::Finish();
    return result;
}
