#pragma once
#include "float_fixture.h"

namespace projectile {
struct Input { float values[28]; };
template<class VM> int Run(int n) {
    floats::Random source{0x5792c0};
    VM vm;
    for (int i=0;i<n;++i) {
        if (i%103==0) vm.Init(i==0 ? 0u : source.Next());
        Input fields;
        for (float& x:fields.values) {
            switch (i%11) {
                case 0: x=0.f; break;
                case 1: x=source.Finite(); break;
                case 2: x=source.Next()&1 ? 1.f : -1.f; break;
                case 3: x=source.Next()&1 ? 0.f : -0.f; break;
                case 4: x=source.Value()*1.e-23f; break;
                default: x=source.Value(); break;
            }
        }
        vm.Draw(fields);
        vm.Stream(i%53==0 || i+1==n);
        std::puts("");
    }
    return 0;
}
} // namespace projectile
