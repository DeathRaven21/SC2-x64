#pragma once
#include "float_fixture.h"
#include <algorithm>
#include <string>

namespace ambientmap {
using U=std::uint32_t;
using floats::Print;
inline U trial;
inline void Check(bool ok) {
    if (!ok) { std::fprintf(stderr,"ambient map trial %u\n",trial);std::abort(); }
}
inline std::string Key(U i) {
    if (!i) return {};
    return std::string(i%3?1:17,char('a'+i%11))+std::to_string(i);
}
inline std::string Text(U i) {
    std::string s(i%32,char('a'+i%26));
    if (i%2) s.append("\0new",4);
    return s;
}
inline void Emit(const std::string& key,const std::string& value) {
    Print(U(key.size()));
    Print(U(value.size()));
    U hash=17;
    for (char c:key) hash=hash*31+static_cast<unsigned char>(c);
    for (char c:value) hash=hash*31+static_cast<unsigned char>(c);
    Print(hash);
}

template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    floats::Random rng{0xa9fb10};
    for (trial=0;trial<n;++trial) {
        Driver driver;
        Print(trial);
        for (U i=0;i<52;++i) {
            auto hint=i%3==0?0:i%3==1?driver.Size():rng.Next()%(driver.Size()+1);
            driver.Insert(hint,Key(rng.Next()%27),Text(i*31+trial));
            if (i%13==12) {
                driver.Trace();
                U a=rng.Next()%(driver.Size()+1),b=rng.Next()%(driver.Size()+1);
                driver.Erase(std::min(a,b),std::max(a,b));
                driver.Trace();
            }
        }
        driver.Erase(0,driver.Size());
        driver.Trace();
        driver.Insert(0,Key(12),Text(31));
        std::putchar('\n');
    }
    Driver::Limit();
    return 0;
}
} // namespace ambientmap
