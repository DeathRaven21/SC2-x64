#include "bdf.h"
#include "bvser.h"
#include "engine_stats.h"
#include "../worldmesh_fixture.h"

namespace worldmesh {
using bvser32::Word;
struct Original {
    Input input;
    U self=Call(0xa970c0);
    Original() {
        Word(self+0x1fc)=Word(self+0x20c)=P(&input);
    }
    ~Original() { Check(Call(0xa96f00,{0,self},{1})==self); }
    bool Load(bool mesh) {
        stats32::Text path{};
        std::strcpy(path.small,"entry.win.bdf");
        path.size=13;
        path.capacity=15;
        stats32::Text storage[128]{};
        stats32::Vector<stats32::Text> list{0,storage,storage,storage+128};
        bool ok=Call(mesh?0xa95e40:0xa95f20,{0,self},{P(&path),P(&list)})&255;
        Check(list.begin==storage && list.end<=storage+128);
        std::vector<std::string> paths;
        for (auto* s=storage;s!=list.end;++s) {
            paths.emplace_back(s->c_str(),s->size);
            Call(0x4034a0,{0,P(s)});
        }
        Paths(paths);
        return ok;
    }
    void Trace() const {
        U mesh=Call(0xa96ee0,{0,self}),decals=Call(0xa96ef0,{0,self});
        Print(U(mesh!=0));Print(U(decals!=0));
        if (mesh) {
            auto* header=reinterpret_cast<U*>(Word(mesh));
            auto* gpu=reinterpret_cast<U*>(Word(mesh+4));
            Print(header[1]);Print(gpu[1]);Print(gpu[3]);
        }
        if (decals) Print(U(Word(decals)!=0));
    }
    void ResetDecals() { Call(0xa960b0,{0,self}); }
    void Unload(bool detached) {
        if (detached) {
            U mesh=Word(self+0x1f8),decals=Word(self+0x208);
            Word(self+0x1f8)=Word(self+0x208)=0;
            Check(Call(0xa96f70,{0,0,0,0,mesh})==mesh);
            Check(Call(0xa96f90,{0,0,0,0,decals})==decals);
        }
        Call(0xa950d0,{0,0,0,0,0,self});
        Call(0xa95110,{0,0,0,0,0,self});
    }
};
} // namespace worldmesh

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    if (!OrigTlsBlock()) return 3;
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    for (unsigned f:{0x10671e0,0x106c0c0,0x106c0a0,0x1097ec0,0x1098040,0x1098090,0x1098220}) Call(f);
    int result=worldmesh::Run<worldmesh::Original>(argc,argv);
    Call(0x1098fb0);
    return result;
}
