#include "platoon_order_host.h"
#include "../platoon_capture_fixture.h"

namespace pcapture {
struct Original : porder::Original {
    U enemy[0x310/4]{0x137c9bc},root=0,task=0;
    explicit Original(Trial trial) : porder::Original(trial) {
        for (int i=0;i<N;++i) capture.Add(32+i);
        auto target=units[N-1].Obj();
        enemy[2]=1;
        for (U d:{0x100,0x120,0x140}) Call(0x402ec0,{0,P(enemy)+d});
        if (trial.t%3) Word(target+0x1b0)=P(enemy);
        Point p{8,3,5};
        std::memcpy(reinterpret_cast<void*>(target+0xb0),&p,12);
        *reinterpret_cast<unsigned char*>(target+0x745)=(trial.t%7)!=1;
        root=Call(0xefe00e,{},{0x44});
        Check(Call(0x9008f0,{0,platoon.Obj()},{root})==root);
        platoon.At(0x100)=root;
    }
    void Child(int index) {
        task=Call(0x8ce490,{0,0,0,0,0,index>=0?units[index].Obj():0},{root});
        Check(task==Word(Word(root+12)+16) && Word(task)==0x1385464);
    }
    void Phase(int n) { Word(task+36)=n; }
    void Dead(int n) { Word(units[n].Obj()+0x18c)=256; }
    void Trace() {
        Value(Call(0x8ce280,{0,task}));Value(Word(task+36));
        for (auto p:{Word(task+0x40),Word(task+0x48)}) Value(p?Word(p-4+0x198):0);
    }
    void Close() {
        Call(0x900960,{0,root},{1});
        platoon.At(0x100)=0;
        Check(!taskcounts32::Count(0x901310));
        for (U d:{0x100,0x120,0x140}) Call(0x402df0,{0,P(enemy)+d});
    }
};
} // namespace pcapture
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    int status=pcapture::Cases<pcapture::Original>(argc>1?std::atoi(argv[1]):256);
    porder::Finish();
    return status;
}
