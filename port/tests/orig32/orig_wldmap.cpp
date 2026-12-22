#include "bdf.h"
#include "height_map.h"
#include "vfs.h"
#include "script_state.h"
#include "diskwatch_probe.h"
#include "../wldmap_fixture.h"

namespace wldmap {
using bvser32::Word;
using bvser32::Slot;
static std::string Value(U address) {
    auto& s=*reinterpret_cast<stats32::Text*>(address);
    return {s.c_str(),s.size};
}
struct Original {
    script32::State state;
    vfs32::Vfs files{{},"."};
    Input input;
    U previousIO=Word(0x1527ca0),previousGeometry=Word(0x1527ca4);
    U storage[0x120/4]{},self=P(storage),control=0;
    explicit Original(const char* dir) {
        files.Add(dir,"/lua/common",true);
        files.Add(dir,"/maps",true);
        Word(0x1527ca0)=Word(0x1527ca4)=Word(P(&input));
        Verify(watch32::Empty());
    }
    ~Original() { Word(0x1527ca0)=previousIO; Word(0x1527ca4)=previousGeometry; }
    void Begin(U i) {
        Word(0x18ca638)=i%5;
        Verify(Call(0xa84d90,{},{self})==self && !watch32::Empty());
        Verify(!Word(self+0x34) && !Word(self+0x3c) && Value(self+0x44).empty());
    }
    bool Load(const char* name) {
        bool result=Call(0xa854d0,{},{self,P(name),P(state.wrapper),P(&control)})&255;
        Verify(!state.Top());
        U first=Word(0x18f0650),last=Word(0x18f0654);
        Print((last-first)/28);
        while (first!=last) {
            Text(Value(first));
            Call(0x4034a0,{0,first});
            first+=28;
        }
        Word(0x18f0654)=Word(0x18f0650);
        return result;
    }
    bool Props(const char* name) {
        return Call(0xa85bf0,{0,self},{P(name),P(&control)})&255;
    }
    void Notify(U action,bool wrong) {
        auto name=Value(self+0x44);
        if (wrong) name+="~";
        else for (char& c:name) if (c>='a' && c<='z') c-=32;
        watch32::SendEvent(reinterpret_cast<watch32::Listener*>(self),name.c_str(),action,1);
        Print(opened);
    }
    bool Reload() { return Call(0xa850e0,{0,self})&255; }
    void Trace() {
        auto terrain=Word(self+0x34);
        auto props=Word(self+0x3c);
        Verify(terrain && props);
        auto map=Word(terrain+4);
        Text(Value(map+0x154c));
        Text(Value(self+0x70));
        Text(Value(self+0x8c));
        for (U j=0xa8;j<=0x11c;j+=4) Print(Word(self+j));
        gpg::Vector3 sun;
        Call(0xa968d0,{0,terrain},{P(&sun)});
        Print(sun);
        U begin=Word(props+4),end=Word(props+8);
        Print((end-begin)/64);
        for (U p=begin;p!=end;p+=64) {
            Text(Value(p));
            Print(Word(p+56)); Print(Word(p+60)&255);
        }
    }
    U terrainCopy[2]{},propCopy[2]{};
    void Retain() {
        for (U i=0;i<2;++i) {
            U address=self+0x34+i*8;
            auto* copy=i ? propCopy:terrainCopy;
            copy[0]=Word(address);
            copy[1]=Word(address+4);
            Verify(Word(copy[1])==(i?0x139da34u:0x139da20u));
            Verify(Word(copy[1]+4)==1 && Word(copy[1]+8)==1 && Word(copy[1]+12)==copy[0]);
            Verify(!Call(Slot(copy[1],3),{0,copy[1]},{0}));
            ++Word(copy[1]+4);
        }
    }
    void End() {
        Call(0xa84ed0,{},{self});
        Verify(watch32::Empty());
        Verify(Word(terrainCopy[1]+4)==1 && Word(propCopy[1]+4)==1);
        Call(0xa84e50,{P(terrainCopy)});
        Call(0xa84e90,{P(propCopy)});
    }
};
} // namespace wldmap

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    watch32::Install();
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    for (unsigned f:{0x10671e0,0x106c0c0,0x106c0a0}) Call(f);
    int result=wldmap::Run<wldmap::Original>(argc,argv);
    std::free(reinterpret_cast<void*>(bvser32::Word(0x18f0650)));
    disk32::Finish();
    return result;
}
