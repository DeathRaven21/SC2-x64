#include "unit_methods.h"
#include "../unitrestrict_fixture.h"

namespace unitrestrict {
using namespace unitmethods32;
struct Original : Scene {
    struct Rules : rules32::Rules {
        Blueprint bp{};
        Rules() : rules32::Rules(0x3c) { vt[7]=P(reinterpret_cast<void*>(At)); }
        static U __thiscall At(Rules* self,int i) {
            self->bp.ordinal=i;
            return P(&self->bp);
        }
    } rules;
    category32::Category& cat=*reinterpret_cast<category32::Category*>(u+0x698);
    Original() : Scene(init) { cat.Init(); }
    ~Original() { cat.Reset(); }
    void Put(const char* name,std::initializer_list<U> items) {
        PutCategory(vm,rules,name,items);
    }
    void Step(const std::string& code) {
        auto& dirty=*reinterpret_cast<unsigned char*>(u+0x18e);
        dirty=0;
        blueprint32::Run(vm,code);
        Record(dirty,cat.helper==P(&rules),cat.first,cat.begin,cat.end);
    }
};
} // namespace unitrestrict
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    unitmethods32::Prepare();
    unitmethods32::Register({0x107b580,0x107b590,0x107b5a0});
    return unitrestrict::Cases<unitrestrict::Original>(argc,argv);
}
