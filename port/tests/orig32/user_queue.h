#pragma once
#include "user_command.h"

namespace usercmd32 {
struct Queue {
    U words[0x70/4]{};
    U Address() { return P(words); }
    explicit Queue(U unit) {
        if (Call(0xaa9550,{},{Address(),unit})!=Address()) std::abort();
    }
    ~Queue() { Call(0xaa95e0,{0,0,0,0,0,Address()}); }
    void Apply(const U* ids,U n) {
        U first=P(ids),end=first+4*n,vector[]{first,end,end,first};
        Call(0xaa9660,{},{Address(),P(vector)});
    }
    void Add(U command,U beat,U reference) {
        Call(0xaa97d0,{command},{Address(),beat,reference});
    }
    void Clear(U beat) { Call(0xaa9860,{0,0,0,0,0,Address()},{beat}); }
    void Remove(U command,U beat) { Call(0xaa98e0,{command},{Address(),beat}); }
    void Advance(U beat) { Call(0xaa9d70,{0,0,0,0,0,Address()},{beat}); }
    U First() { return Call(0xaa9d00,{Address()}); }
    U Last() { return Call(0xaa9d40,{Address()}); }
    U Commands() { return Call(0xaa9970,{},{Address()}); }
    bool Contains(U p) { return (Call(0xaa9e20,{Address(),0,0,0,p})&255)!=0; }
};
} // namespace usercmd32
