#include "scm_factory.h"
#include "vector_unwind.h"
#include "vector_length.h"
#include "../meshlods_fixture.h"

namespace meshlods {
using scm32::Word;
static scm32::Registry* registry;
static scm32::Resource models[Models+1];
static U owner,fetched;
extern "C" __attribute__((used)) U __cdecl LookupLevel(U out,const char* name,U watcher,U type) {
    Check(type==registry->mesh && watcher==owner);
    ++fetched;
    auto& source=models[Index(name)];
    Word(out)=source.mesh;
    Word(out+4)=P(source.handle.control);
    if (source.mesh) ++source.handle.control->strong;
    return out;
}
static __attribute__((naked)) void Asset() {
    asm volatile("pushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl %esi\n\t"
                 "call _LookupLevel\n\taddl $16,%esp\n\tret");
}
static U __thiscall Device(void*) { static U caps[16]{}; return P(caps); }
struct Original {
    U bp[64]{},levels[Limit][14]{},mesh[15]{};
    static void Setup() {
        registry=new scm32::Registry;
        HookJump(0x4d86c0,reinterpret_cast<void*>(Asset));
        static U table[32]{},device=P(table);
        table[0x38/4]=table[2]=P(reinterpret_cast<void*>(Device));
        Word(0x1937314)=1;
        Word(0x18f9760)=P(table);
        Word(0x18f3238)=P(&device);
        Word(0x193560c)=1;
        Call(0x9e13f0);
        vector32::Cleanup(0x9e9710,{0x9e977e});
        U blank[14]{};
        blank[6]=15;
        U copy=Call(0xefe00e,{},{56});
        Call(0x570bd0,{0,0,0,0,0,P(blank)},{copy});
        Call(0x9ea870,{copy});
    }
    static void Finish() {
        Call(0x10baa30);
        delete registry;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0x9e5b10);
        Check(vector32::captured);
    }
    static void Insert() {
        U list[4]{};
        Check(Call(0x9e40a0,{0,P(list)})==1);
        for (U i=0;i<31;++i) {
            U position=list[1],value=i+1;
            Call(0x9e6d00,{P(&position),(trial+13*i)%(i+1)});
            Call(0x9e5950,{P(&value)},{P(list),position});
        }
        Check(!Call(0x9e40a0,{0,P(list)}));
        std::printf("%u ",(list[3]-list[1])/4);
        for (U p=list[1];p!=list[2];p+=4) std::printf("%02x",Word(p));
        Call(0x9e6d60,{},{list[1],list[2]});
        Call(0xbbc8a0,{},{list[1]});
    }
    void Set(const Description& d) {
        bp[0x64/4]=P(levels);
        bp[0x68/4]=bp[0x6c/4]=P(levels+d.count);
        for (U i=0;i<d.count;++i) {
            U* level=levels[i];
            auto* path=Paths[d.paths[i]];
            U size=U(std::strlen(path));
            if (size<16) std::memcpy(level+1,path,size+1);
            else level[1]=P(path);
            level[5]=size;
            level[6]=std::max(15u,size);
            level[7]=Bits(d.cutoffs[i]);
            level[8]=i+5;
            level[9]=(i+trial)&1;
        }
        fetched=0;
    }
    static U Identify(U p) {
        for (U i=0;i<=Models;++i) if (models[i].mesh==p) return i;
        std::abort();
    }
    void Trace(const Description& d) {
        Check(mesh[8]==P(bp) && fetched==d.count && (mesh[13]-mesh[12])/4==d.count);
        std::printf(" %u:%u ",d.count,(mesh[14]-mesh[12])/4);
        for (U i=0;i<d.count;++i) {
            U level=Word(mesh[12]+4*i);
            Check(Word(level+0x3c)==owner);
            U copy=Word(level+0x2c),control=Word(level+0x30);
            Check(copy && copy!=P(levels[i]) && control);
            Check(!Call(0x9ea310,{0,control},{0x153b4b4}));
            for (U f:{0x9ddbf0u,0x9ddc30u}) {
                ++Word(control+4);
                Call(f,{level+0x2c});
                Check(Word(control+4)==1);
            }
            Level(Identify(Word(level+0x24)),Identify(Word(level+0x1c)),
                  Index(reinterpret_cast<stats32::Text*>(copy)->c_str()),
                  Word(copy+0x20),Word(copy+0x24)&255,Word(level+8),Word(level+4)&255);
        }
        if (d.complete) std::printf("bones%u ",Call(0x9df950,{0,0,owner}));
        for (U i=0;i<Models;++i) std::printf("%u,",models[i].handle.control->strong);
    }
    void Load() {
        for (U i=0;i<Models;++i) {
            GenerateModel(i);
            Check(models[i].Load(Paths[i]));
        }
        owner=P(mesh);
        Description initial(0);
        Set(initial);
        Check(Call(0x9df4e0,{},{owner,P(bp),0,0})==owner);
        Trace(initial);
        for (U pass=1;pass<4;++pass) {
            Description next(pass);
            Set(next);
            Call(0x9dfe70,{0,owner},{P(Paths[0])});
            Trace(next);
        }
        Check(Call(0x9df4a0,{0,owner},{0})==owner);
        for (U i=0;i<Models;++i) {
            Check(models[i].handle.control->strong==1);
            models[i].Drop();
        }
    }
};
} // namespace meshlods

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return meshlods::Run<meshlods::Original>(argc,argv);
}
