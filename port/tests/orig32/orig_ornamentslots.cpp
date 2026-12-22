#include "bvser.h"
#include "vector_unwind.h"
#include "vector_length.h"
#include "../ornamentslots_fixture.h"

namespace ornamentslots {
using bvser32::Word;
struct Original {
    U vec[4]{},root[7][2]{};
    struct Mesh {
        U* table;
        U id;
        static U __thiscall Destroy(Mesh* self,U flags) {
            Check(flags==1);
            Release(self->id);
            return P(self);
        }
    } model[8]{};
    U vtable[1]{P(reinterpret_cast<void*>(Mesh::Destroy))};
    U Make(U id) {
        U p=Call(0xefe00e,{},{0x38});
        Check(p);
        std::memset(reinterpret_cast<void*>(p),0,0x38);
        model[id]={vtable,id};
        Word(p+0x20)=P(model+id);
        Word(p+0x24)=id;
        return p;
    }
    static void Setup() {
        bvser32::Redirect();
        Word(0x193560c)=1;
        vector32::Cleanup(0xaad420,{0xaad596,0xaad65b});
        vector32::Cleanup(0xaada70,{0xaadade});
    }
    static void Finish() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0xaad710);
        Check(vector32::captured);
    }
    Original() {
        for (U i=1;i<=6;++i) {
            root[i][0]=Make(i);
            U holder=P(root[i]+1);
            Check(Call(0xaada70,{0,holder},{root[i][0]})==holder);
            U control=root[i][1];
            Check(Word(control+4)==1 && Word(control+8)==1 && Word(control+12)==root[i][0]);
            Check(!Call(0xaaddd0,{0,control},{0}));
        }
        Call(0xaade10,{0,0,0,0,Make(7)});
    }
    ~Original() {
        Call(0xaad000,{0,0,0,0,P(vec)});
        Check(!vec[1] && !vec[2] && !vec[3]);
    }
    U Size() const { return (vec[2]-vec[1])/8; }
    U Capacity() const { return (vec[3]-vec[1])/8; }
    U Read(U i) const {
        U p=vec[1]+8*i;
        return Word(p) ? 256*Word(Word(p)+0x24)+Word(Word(p+4)+4) : 0;
    }
    void Insert(U i,U count,U which,bool alias) {
        U src=alias ? vec[1]+8*which : P(root[which]);
        Call(0xaad420,{},{P(vec),vec[1]+8*i,count,src});
    }
    void Erase(U first,U last) {
        U result=0;
        U p=vec[1]+8*first;
        Check(Call(0xaad280,{0,0,0,0,0,P(vec)},{P(&result),p,vec[1]+8*last})==P(&result));
        Check(result==p);
    }
    void Copy() {
        U copy[48][2]{};
        Check(Size()<=48);
        U end=Call(0xaadfd0,{P(copy),vec[1],0,0,vec[2]});
        Check(end==P(copy+Size()));
        Dump(*this);
        Call(0xaad400,{0,end},{P(copy)});
    }
    void Unroot() {
        for (auto& item:root) Call(0xaac900,{P(item)});
        Dump(*this);
    }
};
} // namespace ornamentslots
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return ornamentslots::Run<ornamentslots::Original>(argc,argv);
}
