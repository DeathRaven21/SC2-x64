#pragma once
#include "float_fixture.h"
#include <vector>

namespace keysort {
struct Key { float x,y,z; };
void Sort(Key*,unsigned count,unsigned budget);
void Pop(Key*,unsigned count);
inline int Run(int argc,char** argv) {
    const int n=argc>1 ? std::atoi(argv[1]) : 2048;
    constexpr unsigned lengths[]{0,1,2,3,31,32,33,40,41,42,43,64,127,128,512,1023};
    floats::Random rng{0x56a650};
    for (int i=0;i<n;++i) {
        unsigned count=i<192 ? lengths[i%16] : rng.Next()%513;
        std::vector<Key> keys(count);
        for (unsigned j=0;j<count;++j) {
            float x;
            switch ((i/16)%12) {
                case 0: x=1; break;
                case 1: x=float(j); break;
                case 2: x=float(count-j); break;
                case 3: x=float(j%2); break;
                case 4: x=float(j>count/2 ? count-j : j); break;
                case 5: x=(j&1) ? -0.f : 0.f; break;
                case 6: x=float(int(rng.Next()%3)-1); break;
                case 7: x=rng.Value(); break;
                default: x=float(int(rng.Next()%31)-15); break;
            }
            keys[j]={x,float(j),rng.Value()};
        }
        const bool pop=count>1 && i%17==0;
        if (pop) for (unsigned j=0;j<count;++j) keys[j].x=float((count-j)/3);
        const auto original=keys;
        if (pop) {
            Pop(keys.data(),count);
        } else {
            const unsigned budget=i<192 || i%5>1 ? count : unsigned(i%5);
            Sort(keys.data(),count,budget);
            for (unsigned j=1;j<count;++j)
                if (keys[j].x<keys[j-1].x) return 3;
        }
        std::printf("%u",count);
        std::vector<bool> seen(count);
        for (const auto& key:keys) {
            const unsigned index=unsigned(key.y);
            if (index>=count || seen[index] || std::memcmp(&key,&original[index],sizeof key)) return 4;
            seen[index]=true;
            std::printf(" %u",index);
        }
        std::puts("");
    }
    return 0;
}
} // namespace keysort
