#include "custom_ai_defs.h"
namespace customaidefs {
struct Original : OriginalDefs {
    void Test(Case t) {
        Setup(t);
        Call(0xc347e0,{},{self,U(t.Level())});
        Dump();
        Clear();
    }
};
} // namespace customaidefs

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    customaidefs::Runtime runtime;
    return customaidefs::Run<customaidefs::Original>(argc,argv);
}