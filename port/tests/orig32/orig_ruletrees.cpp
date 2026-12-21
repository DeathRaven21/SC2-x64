#include "catalog_tree.h"
#include "../ruletrees_fixture.h"

namespace ruletrees {
struct Addresses {
    U create,destroy,insert,erase,next,previous,minimum,maximum;
};
constexpr Addresses entries[]={
    {0x5c02d0,0x5b3930,0x5d1f20,0x5c0210,0x5c4870,0x5d3f70,0x5c5110,0x5cb210}, // Unit
    {0x5c04b0,0x5b3960,0x5d2020,0x5c03f0,0x5cd6b0,0x5d3fd0,0x5cb3c0,0x5cb3a0}, // Projectile
    {0x5c0690,0x5b3990,0x5d2120,0x5c05d0,0x5cd700,0x5d4030,0x5cb570,0x5cb550}, // Prop
    {0x5c0870,0x5b39c0,0x5d2220,0x5c07b0,0x5cd750,0x5d4090,0x5cb720,0x5cb700}, // Mesh
    {0x5c0ea0,0x5b3ab0,0x5b8630,0x5c0de0,0x5cd200,0x5ca020,0x5cbc60,0x5cbc40}, // Ability
    {0x5c11b0,0x5b3ae0,0x5b8810,0x5c10f0,0x5cd570,0x5ca4f0,0x5cbd50,0x5cbd30}, // Weapon
    {0x5c14c0,0x5b3b10,0x5b89f0,0x5c1400,0x5cd480,0x5ca3a0,0x5cbe40,0x5cbe20}, // AnimTree
    {0x5c17d0,0x5b3b40,0x5b8bd0,0x5c1710,0x5cd4d0,0x5ca410,0x5cbf30,0x5cbf10}, // RawAnim
    {0x5c1ae0,0x5b3b70,0x5b8db0,0x5c1a20,0x5cd520,0x5ca480,0x5cc020,0x5cc000}, // AnimPack
    {0x5c1df0,0x5b3ba0,0x5b8f90,0x5c1d30,0x5cd5c0,0x5ca560,0x5cc110,0x5cc0f0}, // Costume
    {0x5c2100,0x5b3bd0,0x5b9170,0x5c2040,0x5cd610,0x5ca5d0,0x5cc200,0x5cc1e0}, // CostumeSet
    {0x5c2410,0x5b3c00,0x5b9350,0x5c2350,0x5cd110,0x5c9ed0,0x5cc2f0,0x5cc2d0}, // Vendor
    {0x5c2720,0x5b3c30,0x5b9530,0x5c2660,0x5cd160,0x5c9f40,0x5cc3e0,0x5cc3c0}, // VendorCostumeItem
    {0x5c2a30,0x5b3c60,0x5b9710,0x5c2970,0x5cd1b0,0x5c9fb0,0x5cc4d0,0x5cc4b0}, // VendorWeaponItem
    {0x5c2d40,0x5b3c90,0x5b98f0,0x5c2c80,0x5cd250,0x5ca090,0x5cc5c0,0x5cc5a0}, // SkirmishEngineer
    {0x5c3050,0x5b3cc0,0x5b9ad0,0x5c2f90,0x5cd2a0,0x5ca100,0x5cc6b0,0x5cc690}, // SkirmishFactory
    {0x5c3360,0x5b3cf0,0x5b9cb0,0x5c32a0,0x5cd2f0,0x5ca170,0x5cc7a0,0x5cc780}, // SkirmishForm
    {0x5c3670,0x5b3d20,0x5b9e90,0x5c35b0,0x5cd340,0x5ca1e0,0x5cc890,0x5cc870}, // Platoon
    {0x5c3980,0x5b3d50,0x5ba070,0x5c38c0,0x5cd390,0x5ca250,0x5cc980,0x5cc960}, // SkirmishResponse
    {0x5c3c90,0x5b3d80,0x5ba250,0x5c3bd0,0x5cd3e0,0x5ca2c0,0x5cca70,0x5cca50}, // SkirmishBase
    {0x5c3fa0,0x5b3db0,0x5ba430,0x5c3ee0,0x5cd430,0x5ca330,0x5ccb60,0x5ccb40}, // SkirmishArchetype
};
struct Map {
    struct { U proxy; Node* head; U count; } tree{};
    const Addresses& a;
    U destroy;
    explicit Map(unsigned type,unsigned round): a(entries[type]),destroy(a.destroy) {
        if (round%2) switch (type) {
            case 0: destroy=0x5bbbb0; break;
            case 14: destroy=0x5bdfd0; break;
            case 15: destroy=0x5be280; break;
            case 16: destroy=0x5be530; break;
            case 18: destroy=0x5bea90; break;
        }
        Call(a.create,{0,0,0,0,P(&tree)});
        Require(tree.head && tree.head->nil && !tree.count);
    }
    ~Map() {
        Call(destroy,{P(&tree)});
        Require(!tree.head && !tree.count);
    }
    U Size() const { return tree.count; }
    Node* At(U i) {
        Node* node=tree.head->left;
        while (i--) Call(a.next,{0,0,P(&node)});
        return node;
    }
    void Insert(const std::string& key,void* token) {
        struct { reftest::Text key; void* value; } pair;
        pair.key.assign(key.data(),key.size());
        pair.value=token;
        struct { Node* node; unsigned char ok; } result{};
        Require(Call(a.insert,{},{P(&tree),P(&result),P(&pair)})==P(&result));
        Require(result.node && !result.node->nil);
        // Out-of-line pair accessors and empty allocator wrappers.
        for (U f:{0x5bdae0u,0x5be850u}) Require(Call(f,{P(result.node)})==P(&result.node->name));
        std::printf("%d %u ",int(result.ok),Index(result.node->value));
    }
    void Erase(U first,U last) {
        Node* result=nullptr;
        Node* end=At(last);
        Require(Call(a.erase,{0,0,0,0,P(&tree),P(&result)},{P(At(first)),P(end)})==P(&result));
        Require(result==end);
        std::printf("%u %u ",Size(),result->nil ? 0 : Index(result->value));
    }
    void Dump() {
        Node* node=tree.head;
        if (Size()) {
            Require(Call(a.minimum,{P(node->parent)})==P(node->left));
            Require(Call(a.maximum,{P(node->parent)})==P(node->right));
        }
        for (U n=0;n<Size();++n) {
            Call(a.previous,{0,0,P(&node)});
            Require(!node->nil);
            Record(std::string(reftest::Data(node->name),node->name.size),node->value);
        }
        Require(node==tree.head->left);
        for (U n=0;n<Size();++n) {
            std::printf("%u ",Index(node->value));
            Call(a.next,{0,0,P(&node)});
        }
        Require(node==tree.head);
    }
};
} // namespace ruletrees

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    blueprint32::Register();
    using rulecatalog::Require;
    for (unsigned f:{0x5bc570u,0x5d0700u,0x5d07c0u}) Require(Call(f,{37})==37);
    for (unsigned f:{0x5c7de0u,0x5cbf50u}) Require(Call(f,{37},{0})==37);
    unsigned n=argc>1 ? std::atoi(argv[1]) : 336;
    for (unsigned i=0;i<n;++i) {
        ruletrees::Map map(i%21,i/21);
        ruletrees::Trial(map,i%21,i/21);
    }
}
