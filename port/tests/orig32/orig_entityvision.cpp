#include "bvser.h"
#include "spatialtree.h"
#include "vision.h"
#include "../entityvision_fixture.h"

namespace entityvision {
using bvser32::Word;
inline unsigned char& Byte(U address) { return *reinterpret_cast<unsigned char*>(address); }
struct Original {
    U context[320]{},entity[0x700/4]{},data[0x120/4]{};
    bool unit;
    U army[0x300/4]{},allies=5,slots[3]{P(army),0,0};
    U VDB() { return P(context)+0x3e0; }
    U Tree() { return P(context)+0x68; }
    explicit Original(const Sample& s) : unit(s.unit) {
        army[0x100/4]=P(&allies);
        army[0x104/4]=P(&allies)+4;
        context[0x408/4]=P(slots);
        context[0x40c/4]=P(slots+3);
        context[0x4c0/4]=context[0x4c4/4]=s.focus;
        Word(0x18ca63c)=P(context);
        Byte(0x15268bb)=s.fog;
        visiontest::Original::Start(VDB(),256,256);
        Call(0x532a30,{},{Tree()});
        Call(0x532bf0,{0,256,0,0,Tree()},{256});
        for (U i=Word(Tree()+4);i!=Word(Tree()+8);i+=4)
            if (Word(i)) tree::Original::InitMasks(tree::Ptr(Word(i)));
        U constant[4]{s.id,0,0,1};
        Check(Call(0xaab1e0,{0,P(constant)},{P(entity),P(context)})==P(entity));
        if (unit) {
            entity[0]=0x13a094c;
            Byte(P(entity)+0x208)=s.hidden;
        }
        Call(0x6099c0,{},{P(data)});
    }
    void Receive(const Step& step) {
        Word(0x18ca63c)=step.present?P(context):0;
        std::memcpy(data+0x54/4,step.from,12);
        std::memcpy(data+0x38/4,step.to,12);
        std::memcpy(data+0xe8/4,step.values,sizeof(step.values));
        data[0xd8/4]=2;
        data[0x114/4]=step.built;
        U enabled=0;
        for (U i=0;i<13;++i) enabled|=(Call(0xaae150,{P(step.values),i})&1u)<<i;
        Print(enabled);
        Call(0xaabb80,{0,P(entity)},{P(data)});
        Byte(0x15268bb)=step.fog;
        if (unit && !step.built) Call(0xab7340,{0,0,0,0,0,P(entity)});
        U address=entity[0x18/4];
        Record(address ? visiontest::Original::Get(address) : nullptr);
    }
    void Close(const Sample& s) {
        Word(0x18ca63c)=P(context);
        if (s.index&0x10) {
            // Run the two member cleanups directly on a live instance.
            Call(0xaacf90,{P(entity)+0x18});
            entity[0x18/4]=0;
            Call(0xaab3e0,{P(entity)+0x10});
            Check(!entity[0x10/4]);
        }
        Call(0xaab3f0,{0,P(entity)});
        Call(0x621170,{},{P(data)});
        Check(visiontest::Tree(reinterpret_cast<visiontest::Original::Node*>(Word(VDB()+32)))==5);
        Call(0x532ae0,{},{Tree()});
        Call(0xa1baa0,{0,VDB()});
        Word(0x18ca63c)=0;
    }
};
} // namespace entityvision
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return entityvision::Run<entityvision::Original>(argc,argv);
}
