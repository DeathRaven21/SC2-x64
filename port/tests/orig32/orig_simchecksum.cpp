#include "bvser.h"
#include "engine_stats.h"
#include "../simchecksum_fixture.h"
#include <cstdarg>

namespace checksum {
using bvser32::Word;
static void SetText(U address,const char* value) {
    auto& s=*reinterpret_cast<stats32::Text*>(address);
    s.size=U(std::strlen(value));
    s.capacity=s.size<16?15:s.size;
    if (s.size<16) std::memcpy(s.small,value,s.size+1);
    else s.heap=const_cast<char*>(value);
}
static U __thiscall Economy(U a) { return a+0x300; }
static U __thiscall Recon(U a) { return Word(a+0x270); }
static void* __thiscall GetVelocity(U e,void* out) { Velocity(out,Word(e+4));return out; }
static int __cdecl Log(std::string* out,const char* fmt,va_list args) {
    char data[512];
    if (std::strstr(fmt,"%I64u")) fmt="    mMaxStorage[%d]=%llu\n";
    int n=std::vsnprintf(data,sizeof data,fmt,args);
    Require(n>=0 && n<int(sizeof data));
    out->append(data,std::size_t(n));
    return n;
}
void Test() {
    U sim[0xb70/4]{},s=P(sim);
    std::string log;
    Word(s+0x24)=Trace()?P(&log):0;
    Word(s+0x918)=Beat();
    Call(0xb7f3f0,{s+0x58});
    U ArmySlots[71]{},ReconSlots[19]{},recon=P(ReconSlots);
    ArmySlots[8]=P(reinterpret_cast<void*>(Recon));
    ArmySlots[9]=P(reinterpret_cast<void*>(Economy));
    ArmySlots[70]=0x810650;
    ReconSlots[18]=0x67fa70;
    U armies[3][0x380/4]{},pointers[3]{},nodes[3][4][0x44/4]{};
    for (U i=0;i<Armies();++i) {
        U a=pointers[i]=P(armies[i]);
        Word(a)=P(ArmySlots);
        Word(a+0x268)=s;
        Word(a+0x270)=P(&recon);
        SetText(a+0x0c,ArmyName(i));SetText(a+0x28,Label(i));
        Totals(reinterpret_cast<void*>(a+0x320),i);
        auto* head=nodes[i][0];
        Word(a+0x284)=P(head);
        head[0]=head[1]=head[2]=P(head);
        head[16]=0x100;
        for (U j=0;j<Research(i);++j) {
            auto* node=nodes[i][j+1];
            node[0]=P(head);
            node[1]=P(nodes[i][j]);
            node[2]=P(head);
            node[5]=Flags(i,j);
            if (j==0) head[0]=head[1]=P(node);
            nodes[i][j][2]=P(node);
            head[2]=P(node);
        }
    }
    Word(s+0x938)=P(pointers);Word(s+0x93c)=P(pointers)+4*Armies();
    U slots[19]{},entities[4][0x200/4]{},bps[4][0x28/4]{};
    slots[18]=P(reinterpret_cast<void*>(GetVelocity));
    U head=s+0xae8;
    Word(head)=Word(head+4)=head;
    for (U i=0;i<Entities();++i) {
        U e=P(entities[i]);
        Word(e)=P(slots);
        Word(e+4)=i;
        Word(e+0x190)=Id(i);
        if (auto* id=BlueprintName(i)) {
            SetText(P(bps[i])+8,id);
            Word(e+0x194)=P(bps[i]);
        }
        auto health=Health(i);
        std::memcpy(reinterpret_cast<void*>(e+0x8c),&health,4);
        Pose(reinterpret_cast<void*>(e+0x98),i);
        Word(e+0x60)=Word(head);
        Word(e+0x64)=head;
        Word(Word(head)+4)=e+0x60;
        Word(head)=e+0x60;
    }
    U random[627]{};
    Random(random);Word(s+0x924)=P(random);
    Call(0x87de60,{},{s});
    if (trial%3) {
        auto value=static_cast<unsigned char>(trial);
        Call(0x885d80,{P(&value),s});
    }
    Show(reinterpret_cast<void*>(s+0x58),log);
}
} // namespace checksum

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace checksum;
    bvser32::Redirect();
    HookJump(0xf04455,reinterpret_cast<void*>(Log));
    for (;trial<U(argc>1?std::atoi(argv[1]):320);++trial) Test();
}
