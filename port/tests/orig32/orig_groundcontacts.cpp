#include "orig32.h"
#include "../groundcontacts_fixture.h"

namespace contacts {
struct Original {
    Sample local[8]{};
    U v[4]{P(local),P(local),P(local+8),P(local)};
    void Insert(U pos,U len,U from,bool alias,U seed) {
        Sample data[25]{};
        if (!alias) for (U j=0;j<len;++j) data[j]=Generate(seed+j);
        U a=alias?v[0]+from*16:P(data);
        Call(0x7bb950,{P(v)},{v[0]+16*pos,a,a+16*len});
    }
    void Print() {
        Show((v[1]-v[0])/16,(v[2]-v[0])/16,v[0]==v[3],reinterpret_cast<void*>(v[0]));
    }
    void Reset() { Call(0x7bb870,{0,0,0,0,P(v)}); }
};
} // namespace contacts
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return contacts::Cases<contacts::Original>(argc,argv);
}
