#include "sti_command_copy.h"

namespace sticmd {
using cmd32::CommandData;
using cmd32::Vector;

static void CheckHelpers(Vector& v) {
    for (U f:{0x61dd10,0x61dd30}) Check(Call(f,{P(&v)})==v.first);
    for (U f:{0x61dd20,0x61dd40}) Check(Call(f,{P(&v)})==v.end);
    U out[64]{};
    U stop=P(out)+4*v.size();
    for (U f:{0x61daf0,0x61db50}) Check(Call(f,{stop,v.end},{v.first})==P(out));
    for (U f:{0x61db20,0x61db80}) Check(Call(f,{0,v.end,v.first},{stop})==P(out));
    Check(Call(0x61dcb0,{P(out),0,v.end},{v.first})==stop);
    Check(Call(0x61dcf0,{0,v.first,v.end},{P(out)})==stop);
    Check(!std::memcmp(out,reinterpret_cast<void*>(v.first),v.size()*4));
}
static void Run(U n) {
    Call(0x61dcd0);
    Call(0x61dce0);
    Vector retained{};
    retained.Init();
    for (U i=0;i<n;++i) {
        CommandData v{},copy{};
        v.Init(i);
        U words[]{0xffeeddcc,0xacbd2201,i,~i};
        U pos=v.entities.first+(i%2 ? 4*v.entities.size() : 0);
        Call(0x61dbb0,{pos},{P(&v.entities),P(words),P(words+i%5)});
        CheckHelpers(v.entities);
        copy.Copy(v);
        copy.Trace();
        CommandData assigned{};
        assigned.Init(i+1);
        Check(Call(0x7f8980,{0,0,0,0,P(&assigned),P(&v)})==P(&assigned));
        assigned.Trace();
        assigned.Destroy();
        Check(Call(0x61de10,{P(&copy.entities),0,0,0,P(&retained)})==P(&retained));
        Show(retained.size());
        Show((retained.capacity-retained.first)/4);
        CheckHelpers(retained);
        v.Destroy();
        for (U j=0;j<retained.size();++j) Check(retained[j]==copy.entities[j]);
        copy.Destroy();
        std::putchar('\n');
    }
    retained.Reset(0x605ae0);
}
} // namespace sticmd

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    sticmd::Run(argc>1 ? std::atoi(argv[1]) : 512);
}
