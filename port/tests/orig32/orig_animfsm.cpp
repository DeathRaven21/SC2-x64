#include "animfsm_world.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    // CAnimNode records its owner and node kind. Neither deleting path
    // owns the object in the first slot.
    for (auto heap:{false,true}) {
        std::uint32_t data[3]{},owner=3;
        auto p=heap?Call(0xefe00e,{},{sizeof(data)}):P(data);
        Call(0x71c130,{p,P(&owner)},{1});
        if (bvser32::Word(p)!=0x136bf98 || bvser32::Word(p+4)!=P(&owner) ||
            bvser32::Word(p+8)!=1) std::abort();
        Call(bvser32::Slot(p,0),{0,p},{unsigned(heap)});
        if (!heap) Call(0x71bef0,{0,p});
        for (auto basic:{false,true}) {
            std::uint32_t node[7]{},flags[2]{0x01010101,2};
            auto ptr=heap?Call(0xefe00e,{},{sizeof(node)}):P(node);
            if (basic) Call(0x72a450,{ptr,P(&owner),0,0,P(flags)},{5});
            else Call(0x72a7e0,{ptr,P(&owner)});
            auto destroy=bvser32::Slot(ptr,0);
            if (destroy!=(basic ? 0x72a410u:0x72a7c0u)) std::abort();
            if (Call(destroy,{0,ptr},{unsigned(heap)})!=ptr) std::abort();
            if (!heap && (node[0]!=0x136bf98 || node[1]!=P(&owner) || node[2]!=!basic))
                std::abort();
        }
        if (owner!=3) std::abort();
    }
    Call(0x1075b10);Call(0x1075b70);Call(0x1075bc0);Call(0x1075c10);Call(0x1075c40);
    return animfsm::Cases<animfsm::Original>(argc,argv);
}
