#include "scm_factory.h"
#include "unitmaterial.h"
#include "spatialtree.h"
#include "vector_unwind.h"
#include "../meshbind_fixture.h"

namespace meshbind {
using scm32::Word;
using unitmaterial::Text;
using unitmaterial::Blueprint;
using unitmaterial::Sheet;
using unitmaterial::Ref;
template<class T> using Vector=stats32::Vector<T>;
using Surface=unitmaterial::Material;
struct Entry { Surface* material; U control; };
struct Set { U index; Text name; Vector<Blueprint> materials; U ordinal; };
struct Level { Text name; float cutoff; U ordinal,immune; Vector<Set> sets; };
static_assert(sizeof(Set)==0x34 && sizeof(Level)==0x38 && sizeof(Entry)==8);
static scm32::Registry* registry;
static scm32::Resource model;
static U service[16]{},factory[12]{},*resources=factory,shaders;
static Sheet sheets[256]{};
static Ref Make(U id) {
    sheets[id].id=id;
    return {id?sheets+id:nullptr,0};
}
static U __thiscall Resources(U) { return P(&resources); }
static U __thiscall Library(U) { return P(&shaders); }
static U __thiscall Device(void*) { static U caps[16]{}; return P(caps); }
static bool __stdcall Blending(U lib) { Check(lib==P(&shaders)); return false; }
static bool __stdcall Testing(U lib,Text*) { Check(lib==P(&shaders)); return false; }
template<bool Deferred>
static Ref* __thiscall Request(U self,Ref* out,const char* path,U watcher,U fallback) {
    Check(self==P(&resources));
    *out=Make(Texture(Deferred,path,watcher!=0,fallback&255));
    return out;
}
extern "C" __attribute__((used)) U __cdecl LookupModel(U out,const char*,U watcher,U type) {
    Check(type==registry->mesh && watcher);
    Word(out)=model.mesh;
    Word(out+4)=P(model.handle.control);
    ++model.handle.control->strong;
    return out;
}
static __attribute__((naked)) void Asset() {
    asm volatile("pushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl %esi\n\t"
                 "call _LookupModel\n\taddl $16,%esp\n\tret");
}
struct Original {
    U bp[64]{},mesh[15]{};
    Level lod{};
    Set sets[MaxSets]{};
    Blueprint inputs[MaxSets][MaxMaterials]{};
    Surface replacement{};
    static inline U* manager=reinterpret_cast<U*>(0x19349e8);
    static void Storage() {
        vector32::Cleanup(0x9e8480,{0x9e84ee});
        U control[4]{0x1394bf0,0,0,0};
        Check(Call(0x9e9330,{0,P(control)},{0})==P(control));
        Check(control[0]==0x133fcbc);

        // Camera collection has a 100-pointer inline range. When the range
        // spills, the first inline word is reused for its saved capacity.
        U storage[104]{};
        storage[3]=P(storage+4);
        storage[4]=P(storage+104);
        storage[0]=Call(0xefa0e2,{},{404});
        storage[1]=storage[2]=storage[0]+404;
        Call(0x9e45a0,{0,0,0,0,P(storage)});
        Check(storage[0]==storage[3] && storage[1]==storage[3] && storage[2]==storage[4]);
        storage[1]+=8;
        Call(0x9e45a0,{0,0,0,0,P(storage)});
        Check(storage[1]==storage[3]);
    }
    static void Setup() {
        registry=new scm32::Registry;
        HookJump(0x4d86c0,reinterpret_cast<void*>(Asset));
        HookJump(0x461650,reinterpret_cast<void*>(Blending));
        HookJump(0x461740,reinterpret_cast<void*>(Testing));
        static U device=P(service);
        service[2]=P(reinterpret_cast<void*>(Device));
        service[14]=P(reinterpret_cast<void*>(Resources));
        service[15]=P(reinterpret_cast<void*>(Library));
        factory[10]=P(reinterpret_cast<void*>(Request<false>));
        factory[11]=P(reinterpret_cast<void*>(Request<true>));
        Word(0x1937314)=1;
        Word(0x18f9760)=P(service);
        Word(0x18f3238)=P(&device);
        Word(0x193560c)=1;
        Call(0x9e13f0);
        Storage();
        Call(0x1097ec0);
        Call(0x1098220);
        Call(0x106af80);
        Call(0x106af60);
        U* db=manager+0xfc/4;
        Call(0x532bf0,{0,128,0,0,P(db)},{128});
        for (U p=db[1];p!=db[2];p+=4)
            if (Word(p)) tree::Original::InitMasks(tree::Ptr(Word(p)));
    }
    static void Finish() {
        Call(0x10baa30);
        delete registry;
    }
    void Trace(U level) {
        auto& groups=*reinterpret_cast<Vector<Vector<Entry>>*>(level+12);
        std::printf(" [%u,%u]",(Word(level+20)-Word(level+16))/16,(Word(level+24)-Word(level+16))/16);
        for (auto* set=groups.begin;set!=groups.end;++set) {
            std::printf(" [%u,%u]",U(set->end-set->begin),U(set->cap-set->begin));
            for (auto* p=set->begin;p!=set->end;++p) {
                auto& m=*p->material;
                Material(m.file.c_str(),m.technique.c_str(),m.state.c_str(),m.mode,m.ordinal,
                    m.blend,m.alpha,m.animateUV,m.prefix[0],m.prefix[1],m.prefix[2],m.prefix[3]);
                for (auto* d=m.defines.begin;d!=m.defines.end;++d)
                    std::printf("|%s=%s",d->key.c_str(),d->value.c_str());
                for (auto& s:m.samplers) std::printf("|%s",s.c_str());
                for (auto& r:m.textures) std::printf(".%u",r.sheet?r.sheet->id:0);
                std::putchar('}');
            }
        }
    }
    void Direct() {
        requests=0;
        meshactor::Request r(trial%5);
        meshactor::Sample sample;
        Word(0x1526944)=floats::Bits(sample.dissolve);
        float cutoff=sample.Cutoff(sample.levels-1);
        ++model.handle.control->strong;
        U actor=Call(0x9e1940,{},{P(manager),r.tick,r.color,P(r.scale),U(r.animated),
            floats::Bits(cutoff),model.mesh,P(model.handle.control),Override()?P(&replacement):0,0});
        Check(actor && Word(actor+0x10)==P(manager+0xfc/4) && !manager[3]);
        U pose=Word(actor+0xe0),flags=Word(actor+0xc8),node=Word(actor+0x14);
        Check(Word(pose)==(r.animated?model.mesh:0));
        meshactor::Trace(Word(actor+0x34),Word(actor+0x28),Word(actor+0x2c),reinterpret_cast<void*>(actor+0x38),
            Word(actor+0x30)&1,(flags>>24)!=0,(flags>>16)&1,Word(pose+0x80),Word(pose+0x28),
            Word(node+0x28),reinterpret_cast<void*>(Word(actor+0x1a8)));
        U resource=Word(actor+0x20),control=Word(actor+0x24);
        Check(Word(control)==0x1394bf0 && !Call(0x9e9300,{0,control},{0x153b4b4}));
        Check(!Word(resource+0x20) && Word(resource+0x34)-Word(resource+0x30)==4);
        U level=Word(Word(resource+0x30));
        Check(!Word(level+0x2c) && !Word(level+0x1c) && !(Word(level+4)&255) && Word(level+0x3c)==resource);
        Check(Word(level+0x24)==model.mesh && Word(level+8)==floats::Bits(cutoff));
        Trace(level);
        Call(0x9e1c30,{0,actor});
        Check(Word(P(manager)+0x80)==P(manager)+0x80);
    }
    void Test() {
        Check(model.Load("/a.scm"));
        bp[0x64/4]=P(&lod);
        bp[0x68/4]=bp[0x6c/4]=P(&lod+1);
        stats32::Init(lod.name,"/a.scm");
        lod.ordinal=Ordinal();
        lod.sets={0,sets,sets+SetCount(),sets+SetCount()};
        for (U i=0;i<SetCount();++i) {
            auto* input=inputs[i];
            stats32::Init(sets[i].name,"");
            sets[i].materials={0,input,input+Count(i),input+Count(i)};
            for (U j=0;j<Count(i);++j) {
                auto values=Fields(i,j);
                auto& m=input[j];
                for (U k=0;k<20;++k) stats32::Init(m.text[k],values[k].c_str());
                m.ordinal=int(Ordinal(i,j));
            }
        }
        Call(0x9d9e20,{},{P(&replacement)});
        replacement.mode=trial%4;
        replacement.prefix[0]=99;
        replacement.prefix[2]=42;
        replacement.ordinal=-3;
        for (U i=0;i<4;++i) replacement.textures[i+8]=Make(Lighting(i));
        U owner=P(mesh);
        Check(Call(0x9df4e0,{},{owner,P(bp),Override()?P(&replacement):0,0})==owner);
        Trace(Word(mesh[12]));
        Call(0x9dfe70,{0,owner},{P("/a.scm")});
        Trace(Word(mesh[12]));
        U level=Word(mesh[12]);
        Call(0x9df330,{0,0,0,0,level});
        Check(Word(level+0x1c)==model.mesh && !Word(level+0x24) && !Word(level+0x2c));
        Trace(level);
        Check(Call(0x9df4a0,{0,owner},{0})==owner);
        Direct();
        Call(0x9d9ff0,{},{P(&replacement)});
        Check(model.handle.control->strong==1);
        model.Drop();
        stats32::Take(lod.name);
        for (U i=0;i<SetCount();++i) {
            stats32::Take(sets[i].name);
            for (U j=0;j<Count(i);++j)
                for (auto& t:inputs[i][j].text) stats32::Take(t);
        }
    }
};
} // namespace meshbind
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return meshbind::Run<meshbind::Original>(argc,argv);
}
