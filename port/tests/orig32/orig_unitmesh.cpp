#include "anipose.h"
#include "unit_runtime.h"
#include "ref_view.h"
#include "../unitmesh_fixture.h"
namespace unitmesh {
using bvser32::Word;
static U __thiscall NoMesh(void*,void*) { return 0; }
static __attribute__((naked)) void Start(U,U) {
    asm volatile(
        "pushl %ebp\n\tpushl %esi\n\tpushl %edi\n\tpushl %ebx\n\t"
        "movl 20(%esp),%ebp\n\tmovl 24(%esp),%esi\n\tsubl $0x120,%esp\n\t"
        "xorl %ebx,%ebx\n\tmovl %esi,0x44(%esp)\n\t"
        "movl $0x79646a,%eax\n\tjmp *%eax");
}
static __attribute__((naked)) void End() {
    asm volatile(
        "addl $0x120,%esp\n\tpopl %ebx\n\tpopl %edi\n\tpopl %esi\n\tpopl %ebp\n\tret");
}
struct Original {
    static void Setup() {
        scm32::Prepare();
        Call(0x1098220);
        pose32::RegisterTypes();
        HookJump(0x796634,reinterpret_cast<void*>(End));
    }
    static void Finish() { pose32::UnregisterTypes(); }
    scm32::Resource mesh;
    unit32::Unit unit;
    U sim[0xb70/4]{},bp[0x900/4]{0x135aef0},vt[18]{},rules[1]{P(vt)};
    U u=unit.Obj(),e=unit.Entity();
    reftest::Text bones[7];
    explicit Original(const std::string& path) {
        Check(mesh.Load(path));
        Word(u+0x19c)=P(bp); Word(u+0x1ac)=P(sim);
        Word(P(sim)+0xae8)=Word(P(sim)+0xaec)=P(sim)+0xae8;
        Word(P(sim)+0x8cc)=P(rules);vt[17]=P(reinterpret_cast<void*>(NoMesh));
        for (U i=0;i<7;++i) bones[i].assign(names[i],std::strlen(names[i]));
    }
    ~Original() {
        U actor=Word(u+0x82c);
        Call(0x712270,{},{actor});Call(0xefe003,{},{actor});
        for (U p:{u+0x3d8,u+0x3e0,u+0x78}) if (Word(p+4)) Call(0x429250,{0,Word(p+4)});
        Check(mesh.handle.control->strong==1);
        mesh.Drop();
    }
    void Mesh(float scale,const Transform& value,bool clear,bool reset) {
        std::memcpy(reinterpret_cast<void*>(u+0xa0),value.data,28);
        bp[0x440/4]=floats::Bits(scale);
        if (!Word(u+0x78)) {
            Word(u+0x78)=mesh.mesh;
            Word(u+0x7c)=P(mesh.handle.control);
            ++mesh.handle.control->strong;
        }
        reftest::Text name;
        if (!clear) name.assign("missing",7);
        Call(0x79f1c0,{0,e},{P(&name),0,reset,1});
    }
    void Pose(const Transform& value,U count) {
        std::memcpy(reinterpret_cast<void*>(u+0xa0),value.data,28);
        bp[0x4e8/4]=P(bones);bp[0x4ec/4]=P(bones+count);
        Start(u,P(bp));
    }
    void Record() {
        U actor=Word(u+0x82c),p=Word(actor);
        Check(p && Word(actor+8)==p && Word(u+0x3d8)==p && Word(u+0x3e0)==p);
        Check(Word(Word(actor+4)+4)==4);
        Emit(U(Word(u+0x78)!=0));Emit(U(Word(p)!=0));
        Emit(reinterpret_cast<void*>(p+0xc),8);
        Emit(pose32::Count(p));
        for (U k=0;k<pose32::Count(p);++k) Emit(pose32::Flags(pose32::Bone(p,k)));
    }
};
} // namespace unitmesh
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return posetest::RunMeshes<unitmesh::Original>(argc,argv,unitmesh::Trace<unitmesh::Original>);
}
