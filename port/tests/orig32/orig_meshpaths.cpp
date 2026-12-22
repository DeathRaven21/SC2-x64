#include "aniresource.h"
#include "statvalues.h"
#include "../meshpaths_fixture.h"

namespace meshpaths {
using ani32::Word;
struct Original {
    U renderer[32]{};
    static stats32::Text* __thiscall Lookup(void* p,stats32::Text* out,const char* name,void* info) {
        Check(p==&ani32::vfs && !info);
        *out={};
        auto found=Resolve(name);
        stats32::Init(*out,found.c_str());
        return out;
    }
    Original() {
        ani32::Setup();
        ani32::vfsSlots[3]=P(reinterpret_cast<void*>(Lookup));
        Call(0x1088820);
        for (U i=0;i<4;++i) stats32::Init(Text(i),"");
        for (U f:{0x1088840u,0x1088890u,0x10888e0u}) Call(f);
    }
    stats32::Text& Text(U i) { return *reinterpret_cast<stats32::Text*>(renderer+4+i*7); }
    ~Original() {
        for (U i=0;i<4;++i) stats32::Take(Text(i));
        for (U p:{0x18ed460u,0x18ed464u,0x18ed468u}) Check(!Word(p));
        for (U f:{0x10bab10u,0x10baac0u,0x10baa70u,0x10baa40u}) Call(f);
    }
    Paths Set(const Paths& names,const char*) {
        stats32::Text inputs[4]{};
        for (U i=0;i<4;++i) stats32::Init(inputs[i],names[i].c_str());
        Call(0x9e2d90,{0,P(renderer)},{P(inputs),P(inputs+1),P(inputs+2),P(inputs+3)});
        Paths result;
        for (U i=0;i<4;++i) {
            result[i]=Text(i).c_str();
            stats32::Take(inputs[i]);
        }
        return result;
    }
};
} // namespace meshpaths

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return meshpaths::Run<meshpaths::Original>(argc,argv);
}
