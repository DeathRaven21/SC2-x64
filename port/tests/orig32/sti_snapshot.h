#pragma once
#include "army_variable.h"
#include "sti_sound.h"
#include "sti_variable.h"
#include "sti_unit_variable.h"
#include "sti_command_copy.h"
#include "../stisnapshot_fixture.h"

namespace snaps {
using bvser32::Word;
using stats32::Vector;
using army32::Variable;
using sti32::EntityPair;
using cmd32::CommandPair;

struct UnitEntry {
    U id,pad;
    unit32::Variable value;
    U extra,pad2;
};
static_assert(sizeof(UnitEntry)==0x460 && offsetof(UnitEntry,extra)==0x458);
struct ResearchEntry { U key,unknown,type,tag; };
static_assert(sizeof(ResearchEntry)==16);

struct Snapshot {
    U pad0[5];
    sounds::Queue sounds;
    U pad1[4];
    Vector<Variable> armies;
    U pad2[8];
    Vector<EntityPair> entities;
    Vector<UnitEntry> units;
    U pad3[12];
    Vector<CommandPair> commands;
    U pad4[12];
    Vector<ResearchEntry> research;

    void Reserve(const Counts& a) { Call(0x61c3d0,{0,0,0,0,P(this),P(a.data())}); }
    Counts Count() const {
        Counts a;
        a.fill(~0u);
        Check(Call(0x61c310,{P(a.data())})==P(a.data()) && a==Counts{});
        Call(0x61c330,{0,P(this),0,0,P(a.data())});
        return a;
    }
    void Destroy() {
        sounds::Reset(sounds);
        Call(0x6216d0,{P(armies.begin),0,0,0,0,P(armies.end)});
        Call(0x6213a0,{P(entities.begin),0,0,0,0,P(entities.end)});
        Call(0x620ff0,{P(units.begin),0,0,0,0,P(units.end)});
        Call(0x620910,{P(commands.begin)},{P(commands.end),0});
        Call(0x621740,{P(armies.begin)});
        Call(0x6213c0,{P(entities.begin)});
        Call(0x621060,{P(units.begin)});
        Call(0x6209c0,{P(commands.begin)});
        Call(0x620770,{P(research.begin)});
        *this={};
    }
};
static_assert(offsetof(Snapshot,sounds)==0x14 && offsetof(Snapshot,armies)==0x34);
static_assert(offsetof(Snapshot,entities)==0x64 && offsetof(Snapshot,units)==0x74);
static_assert(offsetof(Snapshot,commands)==0xb4 && offsetof(Snapshot,research)==0xf4);

template<class T> U Capacity(const Vector<T>& v) { return (P(v.cap)-P(v.begin))/sizeof(T); }
template<class T> U Size(const Vector<T>& v) { return (P(v.end)-P(v.begin))/sizeof(T); }
template<class T> T& Add(Vector<T>& v) {
    Check(v.end!=v.cap);
    std::memset(v.end,0,sizeof(T));
    return *v.end++;
}
inline void Text(const stats32::Text& s) { Payload(s.c_str(),s.size); }
inline void Set(stats32::Text& s,const std::string& value) {
    Call(0x405770,{0,P(&s)},{P(value.data()),U(value.size())});
}
inline void FillAbilities(Variable& v,U i) {
    army32::AbilityInfo a[2]{};
    for (U j=0;j<2;++j) {
        a[j].vt=0x13602b0;
        a[j].name.capacity=15;
        Set(a[j].name,Name(i+j));
        a[j].uses=int(Key(i,j));
    }
    U dest=P(&v)+0x190;
    Call(0x620040,{dest},{Word(dest),P(a),P(a+1+i%2)});
    for (auto& r:a) Call(0x601850,{0,0,0,0,P(&r)});
}

// The fixture owns the first strong reference. The original only increments
// and decrements the control block, and never reaches its dispose callback.
struct PoseOwner {
    U control[3]{0,1,1};
    U sample{};
    void Add(unit32::PoseRef& target) {
        unit32::PoseRef src{P(&sample),P(control)};
        U count=control[1];
        Check(Call(0x61df20,{P(&target),P(&src)})==P(&target));
        Check(target.object==src.object && target.control==src.control && control[1]==count+1);
    }
};
} // namespace snaps
