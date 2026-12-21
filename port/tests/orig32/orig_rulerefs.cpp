#include "entity_category.h"
#include "../rulerefs_fixture.h"

namespace rulerefs {
using namespace blueprint32;
struct Driver {
    rules32::Rules rules{0x70};
    void CheckRefs(U i) {
        U footprints[3]{},result[2]{};
        auto fp=(i&1) ? P(footprints) : 0;
        Verify(Call(0x5cfbd0,{fp,0,0,0,P(result)})==P(result));
        Verify(result[0]==fp && result[1]==Lookup(0x1536c2c));
        category32::Category category{};
        category.Init();
        auto cat=(i&2) ? P(&category) : 0;
        Verify(Call(0x5d4910,{cat,0,0,0,P(result)})==P(result));
        Verify(result[0]==cat && result[1]==Lookup(0x1539198));
        category.Reset();

        alignas(8) U tree[16]{};
        Call(0x605b90,{0,0,0,0,0,P(&rules)},{P(tree)});
        for (U k=0;k<i%9;++k) {
            auto id="category_"+std::to_string(k);
            reftest::Text key;
            key.assign(id.data(),id.size());
            Blueprint item{};
            item.ordinal=k+32;
            Call(0x606020,{0,P(tree)},{P(&key),P(&item)});
        }
        std::printf("%u ",tree[2]);
        Call(0x5d1ec0,{P(tree)});
        Verify(!tree[1] && !tree[2]);
        script32::State vm;
        U meta[5]{},factory[]{0x135eae0,1};
        for (auto name:{"a","b"}) {
            Verify(Call(Word(factory[0]),{0,P(factory)},{P(meta),P(vm.wrapper)})==P(meta));
            Verify(vm.Top()==1 && meta[1]==5);
            Set(vm.Get(),meta,name);
            Release(meta);
        }
        Verify(!vm.Run("assert(a~=b and a.__index==a and b.__index==b and a.__gc==b.__gc)"));
    }
    void Write(FILE* file,U i) {
        bvser32::Writer a(file);
        rules.Bind(a);
        U first=(i&1) ? P(&rules) : 0,second=(i&2) ? P(&rules) : 0;
        Call(0x5cfc90,{0,0,0,0,0,P(&a)},{P(&first)});
        U owner[2]{};
        Verify(Call(0x5d4af0,{P(&second),P(&a)},{P(owner)})==P(&a));
    }
    void Read(FILE* file,U i) {
        bvser32::Reader a(file);
        rules.Bind(a);
        U first=~0u,second=~0u,owner[2]{};
        Call(0x5cfc70,{0,0,0,0,P(&a),P(&first)});
        Verify(Call(0x5d4ae0,{P(owner),P(&a),0,0,0,P(&second)})==P(&a));
        Verify(first==((i&1) ? P(&rules) : 0) && second==((i&2) ? P(&rules) : 0));
        std::printf(" %u%u",bool(first),bool(second));
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    blueprint32::Register();
    rules32::RegisterRules();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    for (unsigned f:{0x1067ff0,0x1068010,0x1068c00,0x1068c10,0x1068c30,0x1068c50,0x1068c70}) Call(f);
    category32::RegisterCategory();
    return rulerefs::Run<rulerefs::Driver>(argc>1 ? std::atoi(argv[1]) : 128,"rulerefs32.tmp");
}
