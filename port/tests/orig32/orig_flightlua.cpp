#include "lua_vector_vm.h"
#include "../flightlua_fixture.h"

namespace flight {
struct Original : luavectors::Original {
    U sim[0xb70/4]{};
    float gravity[3]{};
    Original() {
        sim[0xab8/4]=P(gravity);
        *At<U>(*At<U>(L)+0x22c)=P(sim);
        auto* head=At<U>(0x152933c);
        U previous=*head;
        Call(0x10806d0);Call(0x10806e0);
        for (U p=*head;p!=previous;p=At<U>(p)[4]) {
            auto* b=At<U>(p);
            Metadata(At<char>(b[1]),At<char>(b[2]),At<char>(b[3]));
            Call(*At<U>(*b),{0,p},{P(vm.wrapper)});
        }
    }
    ~Original() { *At<U>(*At<U>(L)+0x22c)=0; }
    void CheckResidual() { Run("function checkz(z) assert(z>0 and z<1e-12) return 0 end"); }
    void Gravity(float value) { gravity[1]=value; }
};
} // namespace flight

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return flight::Cases<flight::Original>(argc,argv);
}
