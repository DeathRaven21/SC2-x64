#include "classic_locale.h"
#include <cstdio>
#include <string>

namespace {
using U=uint32_t;
// The immediately preceding block is checked-iterator runtime support.
// Its tiny allocation stores the pointer to the owning container.
void IteratorSupport() {
    U owner=123,proxy=P(&owner),it=1,copy=0;
    if (Call(0x4ba910,{0,P(&it)})!=P(&it) || it || Call(0x4ba9e0,{0,P(&it)})) std::abort();
    Call(0x4ba930,{0,P(&it)},{P(&proxy)});
    Call(0x4ba920,{0,P(&copy)},{P(&it)});
    if (copy!=it || Call(0x4ba9e0,{0,P(&copy)})!=P(&owner)) std::abort();
    if (Call(0x4ba9c0,{0,P(&it)})!=P(&it)) std::abort();
    for (U n:{1u,4u,32u}) {
        U p=Call(0x4ba9a0,{0,P(&it)},{n});
        if (!p) std::abort();
        reinterpret_cast<U*>(p)[n-1]=0;
        Call(0x4baa00,{0,P(&it)},{p});
        Call(0x4ba9f0,{0,P(&it)},{p,n});
    }
}

bool Parse(const char* text,std::string* parts) {
    U s[5][7]{};
    for (auto& part:s) {
        part[6]=15;
        Call(0x405770,{0,P(part)},{P("PPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPP"),40});
    }
    U result=Call(0x4baa40,{P(s[0])},{P(text),P(s[1]),P(s[2]),P(s[3]),P(s[4])});
    for (int i=0;i<5;++i) {
        const char* p=reinterpret_cast<const char*>(s[i][6]<16?P(s[i]+1):s[i][1]);
        parts[i].assign(p,s[i][5]);
        Call(0x4034a0,{0,P(s[i])});
    }
    return (result&255)!=0;
}
#include "../uri_script.inc"
}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    IteratorSupport();
    RunURI(argc>1?std::atoi(argv[1]):880);
}
