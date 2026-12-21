#pragma once
#include "stiunitconstant_fixture.h"
#include "stiunitarrays_fixture.h"

namespace unitvar {
using anires::Check;
using anires::U;
struct Fields {
    U id;
    std::array<int,5> ints;
    U count;
    int more;
    long long wide;
    int job;
    std::array<float,4> values;
    std::array<std::array<int,3>,3> groups;
    int movement,path;
    std::array<bool,11> flags;
    U other;
};
static_assert(sizeof(Fields)==0x78);
using Amounts=std::array<std::array<float,3>,3>;
using Entities=std::array<U,3>;

struct Input {
    Fields data{};
    Amounts economy{};
    Entities entities{};
    std::array<std::string,2> strings;
    explicit Input(U i) {
        floats::Random r{i+0x618840};
        auto& v=data;
        v.id=r.Next();
        for (auto& x:v.ints) x=int(r.Next());
        v.count=r.Next();
        v.more=int(r.Next());
        auto hi=r.Next();
        v.wide=static_cast<long long>((std::uint64_t(hi)<<32)|r.Next());
        v.job=int(i%4);
        for (auto& x:v.values) x=r.Finite();
        if (i%6==0) v.values[(i/6)%4]=floats::FromBits(0x7f812345);
        for (auto& row:v.groups) for (int& x:row) x=int(r.Next());
        v.movement=int(i%5);
        v.path=int(i%8);
        for (auto& flag:v.flags) flag=bool(r.Next()&1);
        v.other=r.Next();
        for (auto& row:economy) for (float& x:row) x=r.Finite();
        for (auto& id:entities) id=r.Next();
        strings={unitinfo::Name(i),unitinfo::Name(i+23)};
    }
};
inline void Default(const Fields& f) {
    Check(f.id==0xf0000000 && f.other==f.id && !f.job && !f.count && !f.more && !f.wide);
    for (auto i:f.ints) Check(!i);
    Check(f.values==std::array<float,4>{{-1,0,0,0}});
    for (auto& row:f.groups) for (auto x:row) Check(!x);
    Check(!f.movement && f.path==7);
    for (U i=0;i<11;++i) Check(f.flags[i]==(i==4 || i==7 || i>=9));
}
inline void Verify(U i,const Fields& f,const Amounts& economy,const Entities& ent,
                   const std::array<std::string,2>& strings,bool loaded) {
    Input s(i);
    auto& v=s.data;
    Check(f.id==v.id && f.other==v.other && f.job==v.job && f.count==v.count);
    Check(f.more==v.more && f.wide==v.wide && f.ints==v.ints && f.groups==v.groups);
    Check(f.movement==v.movement && f.path==v.path);
    for (U j=0;j<4;++j) {
        auto bits=floats::Bits(v.values[j]);
        Check(floats::Bits(f.values[j])==(bits==0x7f812345 ? 0x7fc12345:bits));
    }
    if (loaded) {
        v.flags[4]=false;
        v.flags[9]=true;
    }
    Check(f.flags==v.flags);
    Check(economy==s.economy && ent==s.entities && strings==s.strings);
}
inline U ListCount(U i,U j) { return (i+3+7*j)%17; }
inline U ListValue(U i,U j,U k) { return 12911*i+701*j+k; }
inline U PoseId(U i,U j) {
    constexpr U samples[][2]={{0,0},{1,1},{1,2},{2,0},{0,2},{2,2},{1,0}};
    return samples[i%7][j];
}
inline float Scale(U id) { return 0.375f*id; }
inline float Time(U id) { return 8.5f*id; }
} // namespace unitvar
