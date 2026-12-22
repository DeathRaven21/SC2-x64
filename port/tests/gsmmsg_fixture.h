#pragma once
#include "gsmplayer_fixture.h"
#include <map>

namespace gsmplayer {
using Pairs=std::map<std::string,std::string>;
inline Pairs Metadata(U i) {
    Pairs result;
    for (U n=0;n<i%7;++n)
        result.emplace(n?std::to_string(11*n+i%3):"",std::string(Bits(i,n)%90,char('A'+n)));
    return result;
}
inline std::string PacketString(U i,U offset) {
    auto s=Name(i,offset);
    if (i%17==0) s.append(1000,'x');
    return s.c_str();
}

inline void Dump(const char* bytes,U size) {
    for (U i=0;i<size;++i) std::printf("%02x",static_cast<unsigned char>(bytes[i]));
    std::putchar('\n');
}
} // namespace gsmplayer
