#include "rule_items.h"
#include "abilitytypes.h"
#include "vendorbp.h"
#include "../ruleitems_fixture.h"

namespace ruleitems {
using namespace bind32;
struct Driver : Items {
    using Items::Items;
    std::string Record(unsigned kind) const {
        constexpr U offsets[]{0x164,0x170,0x17c,0x110,0x1ac,0x128,0x134,0x140,0x14c,0x158};
        constexpr U next[]{0x5cd110,0x5cd160,0x5cd1b0,0x5cd200,0x5cd340,0x5cd480,0x5cd4d0,0x5cd520,0x5cd5c0,0x5cd610};
        auto result=Entries(offsets[kind],next[kind])+Catalog();
        if (kind==3) {
            U head=Word(rules+0x114);
            for (U node=Word(head);node!=head;Call(next[kind],{0,0,P(&node)})) {
                U obj=Word(node+40);
                Check(Word(obj+0x60)==rules);
                auto* id=reinterpret_cast<const stats32::Text*>(obj+0x64);
                result+=bpdata::Text({id->c_str(),id->size});
            }
        }
        if (kind==7) {
            U pack=Word(Word(Word(rules+0x144))+40);
            U first=Word(pack+0x64);
            Check(Word(pack+0x68)-first==72 && Word(pack+0x70)==5);
            Check(Word(first+32)==Call(0x5b6f60,{0,rules},{0}) && !Word(first+68));
        }
        return result;
    }
};
void Setup() {
    ability32::RegisterTypes();
    rules32::RegisterRules();
    vendor32::RegisterVendors();
    for (U a:{0x10655e0,0x1065600,0x1068310,0x1068330,0x1068360,
              0x1068f40,0x1068f60,0x1068f80,0x1068fb0,0x1068ff0,
              0x51c3f0,0x1068410,0x1068430,0x1068450,0x1068470,0x1068490,0x10684b0,0x10684d0,0x1068500,
              0x1068540,0x1068560,0x1068590,0x10685d0,0x10685f0,0x1068610,0x1068640,0x1068680,0x10686a0,
              0x10686d0,0x10686f0,0x1068710,0x1068730,0x1068750,0x1068780,0x10687c0,0x10687e0,0x1075ad0,
              0x1066fe0,0x1068a50,0x1068a60,0x1068a80,0x1068aa0,0x1068ad0,
              0x1068b10,0x1068b30,0x1068b50,0x1068b80,0x1068bc0,0x1068be0,0xb661b0}) Call(a);
    bind32::Install({4,5,6,10,14,18,19,20,23,24});
    CheckKeyCleanup({0x5adfb0,0x5ae440,0x5ae8d0,0x5aefc0,0x5b0230,0x5b1480,0x5b1910,
                     0x5b1da0,0x5b2a70,0x5b2f00,0x5d15b0,0x5d15e0,0x5d1610,0x5d1640});
    CheckKeyAccess();
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    ruleitems::Setup();
    return ruleitems::Run<ruleitems::Driver>(argc>1 ? std::atoi(argv[1]) : 120);
}
