#pragma once
#include "rule_items.h"
#include "unit_types.h"
#include "weapon.h"
#include "entity_category.h"

namespace bind32 {
inline U fs,methods[4],disk[23];

// Only the unit constructor called by the rules registration leaves three
// reflected fields unwritten. Seed exactly those words before construction.
inline U iconOffsets[3],fill=0,initialized=0;
inline void* __cdecl Allocate(std::size_t n) {
    auto* data=std::malloc(n ? n : 1);
    if (n==0x900 && P(__builtin_return_address(0))==0x5ce400) {
        Check(data!=nullptr);
        for (auto offset:iconOffsets) Word(P(data)+offset)=fill;
        ++initialized;
    }
    return data;
}
inline const reftest::Type::Field& Field(reftest::Type* t,const char* name) {
    for (auto* f=t->first;f!=t->end;++f) if (!std::strcmp(f->name,name)) return *f;
    std::abort();
}
inline void SeedIcons() {
    auto* type=reinterpret_cast<reftest::Type*>(Lookup(0x1539c60));
    const auto& general=Field(type,"General");
    unsigned i=0;
    for (auto* name:{"BuildIconPage","BuildIconIndex","BuildIconSortPriority"}) {
        const auto& field=Field(general.type,name);
        auto offset=U(general.offset+field.offset);
        Check(offset<=0x8fc && Word(P(field.type)+8)==4);
        iconOffsets[i++]=offset;
    }
    HookJump(0xefe00e,reinterpret_cast<void*>(Allocate));
}
inline U __thiscall Search(U self,U output,const char* name,U info) {
    Check(self==P(&fs) && !info);
    // Virtual hits only. No disk operations in either runner.
    return Call(0x4058a0,{0,output},{P(name)});
}
inline void Entities() {
    unit32::Register();
    weapon32::RegisterWeapon();
    for (U f:{0x1069070,0x1069090,0x10690b0,0x10690d0,0x10690f0,0x1069120,
              0x10691c0,0x10691e0,0x1069200,0x1069220,0x1069240,0x1069260,0x1069290,
              0x1068de0,0x1068e00,0x1068e20,0x1068e40,0x1068e60,0x1068e90,
              0x1068ed0,0x1068ef0,0x1068f10,0x1068f30}) Call(f);
    category32::RegisterCategory();
    SeedIcons();
    Word(0x18ca488)=P(disk);
    disk[22]=P(&fs);
    fs=P(methods);
    methods[3]=P(reinterpret_cast<void*>(Search));
}
inline void CategoryBindings() {
    for (U f:{0x5acf10,0x106a3b0,0x106b300,0x106b320,0x106b330,0x106b340,0x106b350,0x106b360}) Call(f);
}
struct EntitiesSession : Items {
    using Items::Items;
    std::string Category(U p) const {
        auto& c=*reinterpret_cast<const category32::Category*>(p);
        Check(!c.helper || c.helper==rules);
        auto result=bpdata::U32(c.first)+bpdata::U32(U(c.end-c.begin));
        for (auto* ptr=c.begin;ptr!=c.end;++ptr) result+=bpdata::U32(*ptr);
        return result;
    }
    std::string Lookup(const char* name) const { return Category(Call(0x5b6f90,{0,rules},{P(name)})); }
    std::string Build(U obj) const { return Category(obj+0x578)+Category(obj+0x3a8); }
    void Publish() { Call(0x5b47a0,{},{rules}); }
};
inline void CheckUninitialized() {
    for (U pattern:{0x35353535u,0xa3a3a3a3u}) {
        fill=pattern;
        auto before=initialized;
        EntitiesSession session("RegisterUnitBlueprint{BlueprintId='seed'}");
        Check(initialized==before+1);
        auto unit=Call(0x5b6f60,{0,session.rules},{0});
        for (auto offset:iconOffsets) Check(Word(unit+offset)==pattern);
    }
    fill=0;
}
} // namespace bind32
