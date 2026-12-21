#pragma once
#include "transportrecords_fixture.h"
#include <map>

namespace transportcollections {
using transportrecords::count;
using transportrecords::Data;
using entityser::U;
using entityser::Check;
struct Case {
    U i;
    U Reservations() const { return i*7%25; }
    U Points(U list) const { return (i*17+list*3)%13; }
    U Link(U j) const { return (i+j*3)%(count+1); }
    Data At(U list,U j) const { return {i*419+list*29+j}; }
    template<class Emit> auto Entries(Emit emit) const {
        std::map<std::string,U> expected;
        U n=i%12;
        for (U j=1;j<=n;++j) {
            U h=(i*7+j*3)%8;
            auto key=entityser::Name(h);
            if (h==6) key[1]='\0';
            expected.emplace(key,j);
            emit(key,j);
        }
        return expected;
    }
    auto Sorted() const { return Entries([](const auto&,U){}); }
};
} // namespace transportcollections
