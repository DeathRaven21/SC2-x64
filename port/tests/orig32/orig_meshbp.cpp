#include "meshbp.h"
#include "../meshbp_fixture.h"
namespace meshbp {
using namespace mesh32;
static Spec spec;
static U fs,methods[4],disk[23];
static U __thiscall Search(U self,U output,const char* name,U info) {
    Check(self==P(&fs) && !info);
    auto path=Resolve(name);
    return Call(0x4058a0,{0,output},{P(path.c_str())});
}
static void __thiscall NameHook(Spec* self,stats32::Text* name) {
    Check(self==&spec);
    auto replaced=ResolveName({name->c_str(),name->size});
    Call(0x405770,{0,P(name)},{P(replaced.data()),U(replaced.size())});
}
void Setup() {
    SetupTypes();
    spec.vt[53]=P(reinterpret_cast<void*>(NameHook));
    Word(0x18ca488)=P(disk);
    disk[22]=P(&fs);
    fs=P(methods);
    methods[3]=P(reinterpret_cast<void*>(Search));
    if (binary) return;
    Describe(0x153714c,0x238);
    Describe(0x1537178,0x34);
    Describe(0x15371a4,0x38);
    Describe(0x15371cc,0x88);
    for (U i=0;i<3;++i) Describe(0x15371f0+i*0x70,0x10);
}
std::string Apply(Environment& env,const std::string& source) {
    U raw[0x88/4]{};
    U obj=P(raw);
    Init(obj,spec);
    Call(0x405770,{0,obj+0x40},{P(source.data()),U(source.size())});
    CheckObject(obj,mesh);
    U ref[2]{};
    Check(Call(0x571090,{obj,0,0,0,P(ref)})==P(ref) && ref[0]==obj && ref[1]==mesh);
    auto ok=env.Apply(obj,mesh);
    trace.clear();
    Call(Slot(obj,3),{0,obj});
    auto result=bpdata::U32(ok)+env.Snapshot(obj,mesh)+bpdata::U32(Word(obj+0x84));
    for (U lod=Word(obj+0x64);lod!=Word(obj+0x68);lod+=0x38) {
        result+=bpdata::U32(Word(lod+0x20))+char(Word(lod+0x24));
        for (U set=Word(lod+0x2c);set!=Word(lod+0x30);set+=0x34) {
            result+=bpdata::U32(Word(set+0x30));
            for (U p=Word(set+0x24);p!=Word(set+0x28);p+=0x238)
                result+=bpdata::U32(Word(p+0x234));
        }
    }
    Call(Slot(obj,2),{0,obj},{0});
    return result+trace;
}
void Archive(int n) {
    catalogtest::Driver driver(mesh,0x44,Make);
    catalogtest::Run(driver,n,false,"meshbp32.tmp");
}
void Finish() {
    Check(!Word(Call(0x5488b0)+0x24));
    ShutdownTypes();
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return meshbp::Run(argc,argv);
}
