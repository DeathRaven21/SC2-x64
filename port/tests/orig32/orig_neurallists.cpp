#include "neural.h"
#include "vector_unwind.h"
#include "../neurallists_fixture.h"

namespace neurallists {
struct Original {
    using Object=Network;
    Vector m;
    U p=P(&m);
    bool copy=false;
    static void Setup() {
        bvser32::Redirect();
        vector32::LengthError(0x66aa20);
        vector32::Cleanup(0x66b620,{0x66b6c9});
    }
    explicit Original(U capacity) {
        Check(Call(0x66a790,{0,0,0,0,capacity,p})&255);
        Check(m.begin==m.end && m.capacity==m.begin+4*capacity);
    }
    Original(const Original& source):copy(true) {
        Check(Call(0x66b620,{},{p,source.p})==p);
    }
    ~Original() {
        Call(copy?0x66a7e0:0x66a300,{0,0,0,0,p});
        Check(!m.begin && !m.end && !m.capacity);
    }
    U Size() const { return (m.end-m.begin)/4; }
    bool Is(U index,const Object* value) const {
        return bvser32::Word(m.begin+4*index)==(value ? value->p:0);
    }
    void Insert(U index,U count,Object* item) {
        U value=item ? item->p:0;
        Call(0x66a810,{count},{p,m.begin+4*index,P(&value)});
    }
    void Assign(const Original& source) {
        Check(Call(0x66b6e0,{},{p,source.p})==p);
    }
    void Transfer(const Original& source) {
        Check(!m.begin && !m.end);
        Check(Call(0x66a790,{0,0,0,0,source.Size(),p})&255);
        m.end=Call(0x66c910,{},{source.m.begin,source.m.end,m.begin});
        Check(m.end==m.capacity);
    }
};
} // namespace neurallists
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return neurallists::Run<neurallists::Original>(argc,argv);
}