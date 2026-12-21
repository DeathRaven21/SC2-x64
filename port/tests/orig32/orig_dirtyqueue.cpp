#include "unit_runtime.h"
#include "../dirtyqueue_fixture.h"

namespace dirtyqueue {
using namespace bvser32;
struct Original {
    U sim[0xb70/4]{},head=P(sim)+0xae8;
    unit32::Unit units[count/2];
    unit32::Entity plain[count/2+1];
    Original() { Word(head)=Word(head+4)=head; }
    U At(unsigned i) const { return i&1 ? units[i/2].Entity():plain[i/2].Obj(); }
    void Attach(unsigned i) {
        auto n=At(i)+0x60;
        Word(n)=Word(head);
        Word(n+4)=head;
        Word(Word(head)+4)=n;
        Word(head)=n;
    }
    void Bind(U archive,bool read) {
        for (unsigned i=0;i<count;++i) {
            U ref[2]{};
            Call(Slot(At(i),1),{0,At(i)},{P(ref)});
            if (read) Call(0xb668c0,{0,0,0,0,0,archive},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,archive});
        }
    }
    void Save(FILE* f) {
        Writer a(f);
        Bind(P(&a),false);
        Call(0x877e90,{P(sim),P(&a)});
    }
    void Load(FILE* f) {
        Reader a(f);
        Bind(P(&a),true);
        Call(0x877f20,{0,0,0,0,0,P(&a)},{P(sim)});
    }
    void CheckOrder(Input input) {
        U p=head;
        for (unsigned j=0;j<=input.Size();++j) {
            U item=At(j ? input.Index(j-1):count)+0x60;
            if (!(Word(p+4)==item && Word(item)==p)) std::abort();
            p=item;
        }
        if (!(Word(p+4)==head && Word(head)==p)) std::abort();
    }
};
} // namespace dirtyqueue

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    unit32::RegisterUnits();
    Call(0xb661b0);
    return dirtyqueue::Run<dirtyqueue::Original>(argc,argv);
}
