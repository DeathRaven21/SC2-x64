#pragma once
#include "commandghost_fixture.h"

namespace commandghost {
struct PlacementPlan : Case {
    U count=1+trial%6,chosen=(trial/7)%count;
    bool assigned=trial%5!=0;
    bool building=trial%3!=1;
    float progress=trial%4==1?0:trial%4==2?-.5f:.25f;
    U front=trial%11==2?41u:42u;
    bool Cursor(U index) const { return (trial>>index)&1; }
    float Scale(bool alternate) const { return alternate?scale*2:scale; }
    U Key(U i) const { return i==2?0x80000000u:41+i; }
    U Type(U i,U pass) const {
        if (i==1) return pass==2?2:10;
        if (i==2) return pass==1?2:10;
        return type;
    }
    void Point(float* p,U i,U pass) const {
        p[0]=target[0]+i;
        p[1]=target[1]+pass;
        p[2]=target[2]-i;
    }
    bool Template(U step) const { return step<4 && trial%3==0; }
    bool Delay(U step) const { return step==0 && trial%4!=0; }
    bool Second() const { return trial%7!=5; }
    bool CheckSites() const { return trial%5!=2; }
    bool Water() const { return trial%7==0 && trial%3!=0; }
    U Mode(U step) const { return step==6?0:step>=4?3:2; }
    void Drag(U step,float* a,float* b,float* hover) const {
        a[0]=float(6+trial%5);a[1]=2;a[2]=6;
        b[0]=a[0]+float(step==1?10:3);
        b[1]=3;b[2]=float(6+trial%3);
        hover[0]=11;hover[1]=3;hover[2]=14;
        U nan=0x7fc00000;
        if (!step || step==3) std::memcpy(a,&nan,4);
        if (step==3 && trial%2) std::memcpy(hover+2,&nan,4);
        if (step==5 && trial%5) std::memcpy(b+1,&nan,4);
    }
    template<class Host> void Script(Host& h) const {
        for (U i=0;i<count;++i) h.Cursor(Cursor(i),i,true);
        h.Trace();
        h.Cursor(!Cursor(chosen),chosen,false);
        h.Trace();
        for (U pass=0;pass<3;++pass) {
            h.Step(pass);
            h.Graph(true);
            h.Trace();
            if (pass==1) {
                h.Clear();
                h.Graph(false);
                h.Trace();
            }
        }
        h.Prepare();
    }
};
inline void Stamp(U key,const float* p,bool hidden) {
    std::printf(" q%x.%u",key,hidden);
    Position(p);
}
} // namespace commandghost
