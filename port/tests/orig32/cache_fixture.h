#pragma once
#include "cluster_fixture.h"
struct Block {
    uint16_t rows[9];
    uint32_t Hash() const { return Call(0xb76b90, {0, P(this)}); }
    bool operator<(const Block& b) const { return (Call(0xb76be0, {0, P(this), P(&b)}) & 255) != 0; }
};
struct Grid {
    Handle children[16];
    int level;
    uint32_t Hash() const { return Call(0xb76c50, {P(this)}); }
    bool operator<(const Grid& g) const { return (Call(0xb76cc0, {P(this)}, {P(&g)}) & 255) != 0; }
};
struct Cache {
    uint32_t* impl;
    uint32_t* control;
    Cache() { Call(0xb76d10, {0,0,0,0,0,P(this)}); }
    Cache(const Cache&) = delete;
    Cache& operator=(const Cache&) = delete;
    ~Cache() { Call(0xb76ef0, {P(this)}); }
    Handle Get(const Block& b) {
        Handle h;
        Call(0xb76f30, {P(this),0,0,0,P(&h)}, {P(&b)});
        return h;
    }
    Handle Get(const Grid& g) {
        Handle h;
        Call(0xb76f50, {P(this),0,0,0,P(&h)}, {P(&g)});
        return h;
    }
    unsigned CellCount() const { return impl[4]; }
    unsigned ParentCount() const {
        // Count live nodes. During recursive eviction 0xb788b0 can clear the
        // list before 0xb78660 decrements its private size word (underflow).
        auto* head = reinterpret_cast<uint32_t*>(impl[15]);
        unsigned count = 0;
        for (auto* p = reinterpret_cast<uint32_t*>(*head); p != head; p = reinterpret_cast<uint32_t*>(*p))
            ++count;
        if (count != impl[16] && !(count == 0 && impl[16] == UINT32_MAX)) abort();
        return count;
    }
};
inline int Owned(const Handle& h) {
    auto p = reinterpret_cast<uint32_t*>(h.Get());
    return !!p[1] + 2 * !!p[2];
}
