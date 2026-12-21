#include "script_state.h"
#include "bvser.h"
#include "ref_view.h"
#include "../armordef_fixture.h"

namespace armor {
using namespace bvser32;
struct Original {
    script32::State vm;
    void Run(const std::string& source,const char* name) {
        Check(!vm.Run(source.c_str()));
        Call(0xecf870,{},{vm.Get(),P("marker")});
        U list[3]{};
        Check(Call(0x624720,{},{P(list),P(vm.wrapper),P(name)})==P(list));
        Check(vm.Top()==1);
        Call(0x46f8c0,{},{vm.Get(),P("path")});
        Emit(reinterpret_cast<char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),2});
        U n=0;
        for (U p=Word(list[1]);p!=list[1];p=Word(p)) {
            Check(++n<=list[2]);
            Emit(reftest::Data(*reinterpret_cast<reftest::Text*>(p+8)));
        }
        Check(n==list[2] && vm.Top()==0);
        Call(0x4eaf30,{0,0,0,0,P(list)});
    }
};
} // namespace armor

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return armor::Cases<armor::Original>(argc>1?std::atoi(argv[1]):256);
}
