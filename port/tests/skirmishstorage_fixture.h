#pragma once
#include <vector>

namespace abilityvec {
using Codes=std::vector<U>;
inline U signature;
inline void Observe(U n) { signature=(signature^n)*16777619u; }

template<class V>
void RunStorage(U rounds,U k) {
    kind=k;
    V previous;
    for (trial=0;trial<rounds;++trial) {
        signature=2166136261u;
        ordinal=0;
        const U n=Count();
        V v,seed;
        Codes expected;
        v.Resize(n);
        for (U j=0;j<n;++j) {
            v.Set(j,Code(j));
            expected.push_back(Code(j));
        }
        const U fill=Code(14);
        seed.Resize(1);
        seed.Set(0,fill);
        v.Verify(expected);
        V copy(v);
        copy.Verify(expected);
        V appended;
        for (U j=0;j<9;++j) appended.Append(seed);
        appended.Verify(Codes(9,fill));
        appended.Clear();
        appended.Verify({});
        previous.Assign(copy);
        previous.Assign(previous);
        previous.Verify(expected);
        if (n) {
            copy.Set(n/2,fill);
            v.Verify(expected);
            copy.Assign(v);
            copy.Verify(expected);
        }

        // First fill insertion must reallocate in a full vector. The next
        // operates inside spare capacity with either a long or short tail.
        auto insert=[&](U index,U count) {
            copy.Insert(index,count,seed);
            expected.insert(expected.begin()+index,count,fill);
            copy.Verify(expected);
        };
        insert(n ? trial%(n+1):0,1+trial%4);
        copy.Reserve(U(expected.size())+18);
        copy.Reserve(2);
        copy.Verify(expected);
        const U pos=trial%2 ? U(expected.size())-1:0;
        insert(pos,(trial*3)%7);
        previous.Reserve(U(expected.size())+1);
        previous.Assign(copy);
        previous.Verify(expected);
        const U begin=trial%U(expected.size()),last=begin+trial%(U(expected.size())+1-begin);
        copy.Erase(begin,last);
        expected.erase(expected.begin()+begin,expected.begin()+last);
        copy.Verify(expected);
        copy.Swap(copy);
        copy.Verify(expected);
        seed.Swap(copy);
        seed.Verify(expected);
        copy.Verify({fill});
        previous.Assign(seed);
        previous.Verify(expected);
        if (trial%4==0) {
            seed.Erase(0,U(expected.size()));
            previous.Assign(seed);
            previous.Verify({});
        }
        std::printf("%u %u %08x\n",kind,trial,signature);
    }
}
} // namespace abilityvec
