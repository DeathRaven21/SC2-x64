#pragma once
#include "gamelightfx_fixture.h"

namespace lightfxsteps {
using gamelightfx::U;
using gamelightfx::Check;
using gamelightfx::Bits;
struct Step { float duration; U color; };
static_assert(sizeof(Step)==8);
inline Step Value(U i) {
    return {(int(i%10007)-5000)*0.03125f,(i*0x39213cbfu)^0xa8ed0925u};
}
template<class V> void Dump(const V& v) {
    std::printf(" %u/%u",v.Size(),v.Capacity());
    for (U j=0;j<v.Size();++j) {
        auto item=v.At(j);
        gamelightfx::Item(Bits(item.duration),item.color);
    }
}

template<class V> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        V v;
        for (U j=0;j<(i/11)%17;++j) v.Append(Value(i-j));
        {
            V src;
            for (U j=0;j<i%29;++j) {
                src.Append(Value(i*29+j));
                std::printf(".%u",src.Capacity());
            }
            src.Assign(src);
            v.Assign(src);
            Check(!v.Size() || v.First()!=src.First());
            src.Clear();
            Check(!src.Size());
        }
        // The copy remains valid after the source and its allocation die.
        Dump(v);
        U pos=(i>>2)%(v.Size()+1);
        v.Insert(pos,Value(i+0x84848u));
        Check(v.At(pos).color==Value(i+0x84848u).color);
        v.Insert(v.Size(),Value(i+0x15151u));
        U first=(i/3)%(v.Size()+1),last=first+(i/5)%(v.Size()-first+1);
        v.Erase(first,last);
        Dump(v);
        V copy;
        for (U j=0;j<20;++j) copy.Append(Value(i+j));
        copy.Clear();
        copy.Assign(v);
        copy.Erase(0,copy.Size());
        Check(!copy.Size());
        copy.Append(Value(~i));
        v.Assign(copy);
        Dump(v);
        std::puts("");
    }
    return 0;
}
} // namespace lightfxsteps
