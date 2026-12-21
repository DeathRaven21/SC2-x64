#pragma once
#include "bvser.h"
#include "sim_unit_map.h"

namespace usercmd32 {
using bvser32::Word;
using U=std::uint32_t;
// The current user view owns the database referenced by command destructors.
// The original clears that global before destroying the database as a whole.
struct Database {
    U data[0xcc0/4]{};
    U Address() { return P(data); }
    explicit Database(U source) {
        if (Call(0xaa8380,{},{Address(),source})!=Address()) std::abort();
    }
    ~Database() { Call(0xaa8430,{},{Address()}); }
    U Allocate() {
        U id=0;
        Call(0xaa8630,{0,0,0,0,Address()},{P(&id)});
        return id;
    }
    U Find(U id) { return Call(0xaa8690,{0,0,0,0,Address()},{id}); }
    U Create(U constant,bool pending,U beat) {
        return Call(0xaa8550,{0,Address()},{constant,pending,beat});
    }
    void Advance(U beat) { Call(0xaa87c0,{},{Address(),beat}); }
    void Remove(const U* first,U count) {
        U begin=P(first),end=begin+count*4;
        U vector[]{0,begin,end,end};
        Call(0xaa86f0,{},{Address(),P(vector)});
    }
};
inline void Visit(U p,U head) {
    if (p==head) return;
    Visit(Word(p),head);
    std::printf("%x ",Word(Word(p+16)+0x1a0));
    Visit(Word(p+8),head);
}
} // namespace usercmd32
