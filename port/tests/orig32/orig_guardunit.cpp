#include "unit_runtime.h"
#include "../guardunit_fixture.h"

namespace guardunit {
using bvser32::Word;
struct Formation {
    U* vt;
    U id;
    static void __thiscall Destroy(Formation* self,U flags) {
        Check(flags==1);
        Show(0xf0+self->id);
    }
};
struct Actors {
    unit32::Unit units[n];
    Formation formation[n]{};
    U destroy=reinterpret_cast<U>(&Formation::Destroy);
    void Init(U j,U id) {
        U u=units[j].Obj();
        Word(u+0x198)=id;
        for (U p:{u+0x7b0,u+0x7f0}) {
            Word(p)=Word(p+4)=p;
            Word(p+8)=Word(p+12)=Word(p+20)=p+24;Word(p+16)=p+40;
        }
    }
    ~Actors() {
        for (auto& v:units) {
            U u=v.Obj();
            for (U p:{u+0x7b0,u+0x7f0}) Call(0x62ab00,{0,0,0,0,p});
        }
    }
    void Form(U j) {
        U u=units[j].Obj();
        if (Word(u+0x7d8)) return;
        formation[j]={&destroy,j};
        Word(u+0x7d8)=P(&formation[j]);
    }
    void Direct(U j) {
        U u=units->Obj(),v=j<n ? units[j].Obj() : 0;
        Form(0);Call(0x79dc70,{v,0,0,0,u});Call(0x79dd00,{v},{u});
        for (U p:{u+0x7b0,u+0x7f0}) Show((Word(p+12)-Word(p+8))/4);
        Form(0);Call(0x79dcb0,{v,0,0,0,u});Call(0x79dd30,{v},{u});
    }
    void Release(U j) { Call(0x79dcb0,{0,0,0,0,units[j].Obj()}); }
    void Front(U kind) {
        U u=units->Obj(),queue[11]{},c[0x170/4]{},link[2]{};
        if (kind>0) Word(u+0x75c)=P(queue);
        if (kind>1) { queue[4]=P(link);queue[5]=P(link)+8; }
        if (kind>2) link[0]=P(c)+4;
        if (kind>3) Word(P(c)+0x160)=units[1].Obj()+4;
        Show(Call(0x79b8f0,{u})==units[1].Obj());
        Word(u+0x75c)=0;
    }
    void Set(U i,U j,bool guard) {
        U u=units[i].Obj(),v=j<n ? units[j].Obj() : 0;
        auto& dirty=*reinterpret_cast<unsigned char*>(u+0x9b2);
        dirty=0;
        if (guard) Call(0x799cb0,{},{u,v});
        else Call(0x799d70,{0,0,0,0,v},{u});
        Check(dirty==1);
    }
    void Dump() {
        for (auto& a:units) {
            U u=a.Obj();
            for (U f:{0x6928a0,0x6928d0}) {
                auto p=Call(f,{u});Show(p?Word(p+0x198):0);
            }
            Show(bool(Call(0x79dce0,{u})));
            Call(0x79dcf0,{u});
            for (U p:{u+0x7b0,u+0x7f0}) {
                Show((Word(p+12)-Word(p+8))/4);
                for (U i=Word(p+8);i!=Word(p+12);i+=4) Show(Word(Word(i)+0x190));
            }
        }
    }
};
} // namespace guardunit

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return guardunit::Run<guardunit::Actors>(argc,argv);
}
