#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

namespace modelsight {
using U=std::uint32_t;
constexpr int width=32,height=24;

struct Sample {
    bool fog,active[4],enabled[4],hasModel,shown;
    U allies[4],focus,local,id,seed;
    int x,z,layer;
    float pos[3];

    explicit Sample(U n) {
        seed=n*55161u+4729;
        auto next=[&](U bound) { seed=seed*1664525u+1013904223u; return (seed>>10)%bound; };
        focus=n%5<4 ? n%5 : ~0u;
        local=next(5);
        if (local==4) local=~0u;
        for (U i=0;i<4;++i) {
            allies[i]=next(16);
            enabled[i]=next(8)!=0;
            active[i]=next(4)!=0;
        }
        fog=(n%9)!=0;
        shown=(n&4)!=0;
        hasModel=(n%17)!=0;
        id=((n%4)<<28)|n;
        x=int(next(width/2+4))-2;
        z=int(next(height/2+4))-2;
        pos[0]=float(x)*2.f+float(next(8))*.25f;
        pos[1]=19;
        pos[2]=float(z)*2.f+float(next(8))*.25f;
        layer=1<<next(5);
    }
    std::int8_t Value(U army,U grid,U cell) const {
        U v=(seed+army*9923u+grid*26591u+cell*757u) % 11;
        return v<2 ? -1 : v>=10 ? 1 : 0;
    }
};

inline void Out(bool b) { std::putchar('0'+int(b)); }
inline void Check(bool b) { if(!b) std::abort(); }

template<class Test>
int Run(int argc,char** argv) {
    U count=argc>1 ? std::strtoul(argv[1],nullptr,10) : 4096;
    for (U i=0;i<count;++i) {
        Sample s(i);
        Test t(s);
        for (U army=0;army<4;++army) for (U mask=0;mask<4;++mask) {
            Out(t.Cell(army,mask,s.x,s.z));
            Out(t.At(army,mask,s.pos));
        }
        for (U army=0;army<4;++army) {
            auto radius=float((s.seed+army*5)%19)*.375f;
            float area[]={s.pos[0]-radius,s.pos[2]-radius,s.pos[0]+radius,s.pos[2]+radius};
            Out(t.Area(army,area));
            if (s.enabled[army]) for (U mask=0;mask<4;++mask) {
                int vision[]={s.x,s.z,s.x+int(i%5),s.z+int(i%7)};
                int water[]={s.x/2,s.z/2,s.x/2+int(i%6),s.z/2+int(i%4)};
                Out(t.Cells(army,mask,vision,water));
            }
        }
        for (U mode:{4u,4u,2u,1u,4u,2u,4u,0u}) {
            Out(t.Hidden(mode));
            Out(t.Update(mode,true));
            if (mode==1) Out(t.Update(4u,false));
        }
        Out(t.ReleaseProp());
        std::putchar('\n');
    }
    return 0;
}
} // namespace modelsight
