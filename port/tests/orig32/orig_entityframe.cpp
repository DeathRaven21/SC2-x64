#include "sti_variable.h"
#include "unit_runtime.h"
#include "../entityframe_fixture.h"

namespace entityframe {
using bvser32::Word;
inline unsigned char& Byte(U address) { return *reinterpret_cast<unsigned char*>(address); }
struct Original {
    alignas(8) U actor[0x2f0/4]{};
    unit32::Entity parent,children[6];
    U frame[0xa4/4]{},sim[0xb30/4]{},army[5]{},links[6]{};
    U e=P(actor),a=P(frame),head=P(sim)+0xae8;
    sti32::Variable& v=*reinterpret_cast<sti32::Variable*>(e+0x70);
    bool prop;
    explicit Original(bool isProp) : prop(isProp) {
        unit32::SetupEntity(e);
        if (prop) Word(e)=0x137bf74;
        v.Init();
        Word(e+0x1a4)=P(sim);
        Word(head)=Word(head+4)=head;
        Word(parent.Obj()+0x190)=0x300007;
        for (U i=0;i<6;++i) Word(children[i].Obj()+0x190)=0x400001+i;
    }
    ~Original() {
        v.Drop();
        Call(0x6213a0,{Word(a+0x68),0,0,0,0,Word(a+0x6c)});
        for (U offset:{0x48,0x68,0x88,0x98}) if (Word(a+offset))
            Call(0x6213c0,{Word(a+offset)});
    }
    void Add(Step s,bool last) {
        Word(e+0x1a8)=s.Flag(0)?P(army):0;
        Word(e+0x238)=Word(e+0x244)=s.mode;
        Byte(e+0x1a0)=s.Flag(1);
        Byte(e+0x1a2)=last || s.Flag(2);
        Word(e+0x190)=s.id;
        Word(e+0x198)=s.value;
        Byte(e+0x19c)=s.Flag(3);
        Word(e+0x1ec)=s.Flag(4)?parent.Obj()+4:0;
        Word(e+0x1e0)=P(links);Word(e+0x1e4)=P(links+s.count);
        for (U i=0;i<s.count;++i) {
            auto id=s.Child(i);
            links[i]=id==invalid?0:children[id-0x400001].Obj();
        }
        v.flags[2]=s.Flag(5);v.flags[6]=s.Flag(6);v.flags[1]=s.Flag(7);
        v.i110=int(s.value);
        Word(head)=Word(head+4)=e+0x60;
        Word(e+0x60)=Word(e+0x64)=head;
        if (prop) {
            Byte(e+0x2e4)=s.Flag(8);
            v.flags[4]=s.Flag(9);
            v.visibility=int(s.mode);
            for (U i=0;i<2;++i) {
                auto p=s.Pose(i!=0);
                std::memcpy(v.pose[i],p.data(),sizeof(v.pose[i]));
            }
        }
        Call(Word(Word(e)+0x38),{0,e},{a});
        Show(v.visibility);
        Show(v.flags[4]+2*Byte(e+0x1a3)+4*(Word(head)!=head)+8*v.flags[2]+16*v.flags[6]);
        Show(v.id);Show((v.arrays.attach[1]-v.arrays.attach[0])/4);
    }
    void Output() {
        Show((Word(a+0x4c)-Word(a+0x48))/16);
        for (U p=Word(a+0x48);p!=Word(a+0x4c);p+=16) {
            Show(Word(p));Show(Word(p+8));Show(Byte(p+12));
        }
        Show((Word(a+0x8c)-Word(a+0x88))/4);
        for (U p=Word(a+0x88);p!=Word(a+0x8c);p+=4) Show(Word(p));
        Show((Word(a+0x9c)-Word(a+0x98))/4);
        for (U p=Word(a+0x98);p!=Word(a+0x9c);p+=4) Show(Word(p));
        Show((Word(a+0x6c)-Word(a+0x68))/sizeof(sti32::EntityPair));
        for (U p=Word(a+0x68);p!=Word(a+0x6c);p+=sizeof(sti32::EntityPair)) {
            const auto& value=reinterpret_cast<sti32::EntityPair*>(p)->value;
            Show(Word(p));Show(value.id);Show(value.visibility);Show(value.i110);
            auto& f=value.flags;
            Show(f[1]+2*f[2]+4*f[4]+8*f[6]);
            auto* ids=value.arrays.attach;
            Show((ids[1]-ids[0])/4);
            for (U j=ids[0];j!=ids[1];j+=4) Show(Word(j));
        }
    }
};
} // namespace entityframe
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x106f570);
    return entityframe::Cases<entityframe::Original>(argc,argv);
}
