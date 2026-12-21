#pragma once
#include "neural_fixture.h"
#include <array>

namespace neurallists {
using namespace neural;

template<class List> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    List::Setup();
    using Pool=std::array<typename List::Object,5>;
    Pool pool;
    floats::Random rng{0x66b620};
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        auto next=[&]() -> typename List::Object* {
            U k=rng.Next()%6;
            return k<pool.size() ? &pool[k]:nullptr;
        };
        auto dump=[&](const List& list) {
            Print(list.Size());
            for (U j=0;j<list.Size();++j) {
                U index=0;
                for (U k=0;k<pool.size();++k)
                    if (list.Is(j,&pool[k])) index=k+1;
                Check(index || list.Is(j,nullptr));
                Print(index);
            }
        };
        List empty(0),values(i%2 ? 18:1);
        List copiedEmpty(empty);
        values.Insert(0,4,next());
        values.Insert(2,1,next());      // inserted count below trailing length
        values.Insert(4,3,next());      // inserted count above trailing length
        values.Insert(7,0,next());
        values.Insert(8,1,nullptr);
        dump(values);
        List copied(values),assigned(i%4 ? 11:1);
        assigned.Insert(0,1,next());
        assigned.Assign(values);
        assigned.Assign(assigned);
        dump(assigned);
        values.Insert(i%9,2,next());
        dump(values);
        dump(copied);
        copiedEmpty.Transfer(copied);
        dump(copiedEmpty);
        values.Assign(copied);
        dump(values);
        assigned.Assign(empty);
        dump(assigned);
        assigned.Insert(0,3,next());
        dump(assigned);
        std::putchar('\n');
    }
    return 0;
}
} // namespace neurallists