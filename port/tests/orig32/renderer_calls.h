#pragma once

static void CheckRendererCalls(unsigned* dev, bool dx10, unsigned index) {
    Regs self{0,P(dev)};
    auto* vt=reinterpret_cast<unsigned*>(*dev);
    auto* head=reinterpret_cast<unsigned*>(Call(vt[0x1c/4],self,{index}));
    Check(head[4] && head[5]);
    unsigned result[2]{~0u,~0u};
    auto& count=reinterpret_cast<unsigned*>(head[5])[1];
    auto owners=count++;
    Check(Call(vt[0x68/4],self,{P(result),head[4],head[5]})==P(result));
    Check(!result[0] && !result[1] && count==owners);
    Call(vt[0x78/4],self);
    Call(vt[0x7c/4],self);
    Call(vt[0xdc/4],self,{index,~index});
    unsigned draw[7]{0x13a6cc4};
    Call(vt[0xe8/4],self,{P(draw),index,0,~index});
    if (dx10) {
        Call(vt[0xc4/4],self,{index});
        Call(vt[0xc8/4],self);
    }
}
