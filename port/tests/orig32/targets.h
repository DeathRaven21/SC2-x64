#pragma once
#include "orig32.h"

// Read each returned context field individually. The original vptr and its
// alignment bytes are not part of the portable transcript.
struct Target {
    U ptr=0, control=0;
    static U At(U p) { return *reinterpret_cast<U*>(p); }
    U Slot(U i) const { return At(At(ptr)+4*i); }
    U Invoke(U i,std::initializer_list<U> args={}) const { return Call(Slot(i),{0,ptr},args); }
    U* Words() const {
        U p=Invoke(1);
        Check(p==ptr+4);
        return reinterpret_cast<U*>(p);
    }
    void Color() const {
        U* p=Words();
        RenderTargetContext c(p[1],p[2],p[3]);
        c.asTexture=p[4]&255; c.sampleType=p[5]; c.sampleQuality=p[6]; c.option1c=p[7];
        Context(c);
    }
    void Depth() const {
        U* p=Words();
        DepthStencilTargetContext c(p[1],p[2],p[3]);
        c.asTexture=p[4]&255; c.sampleType=p[5]; c.sampleQuality=p[6]; c.option1c=p[7]; c.option20=p[8];
        Context(c);
    }
    void Cube() const {
        U* p=Words();
        Context(CubeRenderTargetContext(p[1],p[2]));
    }
    void Make(U* dev,U slot,const void* context) {
        U fn=At(*dev+slot);
        Check(Call(fn,{0,P(dev)},{P(this),P(context)})==P(this));
        Check(ptr && control && At(control+4)==1 && At(control+12)==ptr);
        Check(!Call(At(At(control)+12),{0,control},{0}));
    }
    void Drop() { Call(0xb99aa0,{P(this)}); }
};
