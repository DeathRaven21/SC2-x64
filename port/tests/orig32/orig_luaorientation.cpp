#include "lua_vector_vm.h"
#include "../luaorientation_fixture.h"

namespace luavectors {
struct OriginalOrientation : Original {
    OriginalOrientation() {
        Call(0x1098220);
        Call(0x544800);
        U* head=At<U>(0x1528288);
        for (U i=0;i<4;++i) {
            U previous=*head;
            U* entry=At<U>(Call(0x1068050+16*i));
            Check(*head==P(entry) && entry[4]==previous && !entry[6]);
            Metadata(At<char>(entry[1]),At<char>(entry[2]),At<char>(entry[3]));
            Call(*At<U>(entry[0]),{0,P(entry)},{P(vm.wrapper)});
        }
        Check(!vm.Top());
    }
};
} // namespace luavectors

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return luavectors::TestOrientation<luavectors::OriginalOrientation>(argc>1 ? std::atoi(argv[1]) : 1024);
}
