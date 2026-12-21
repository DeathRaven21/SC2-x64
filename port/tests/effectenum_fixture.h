#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace effectenum {
using U=unsigned;
struct Entry { int value;std::string token; };
inline std::vector<Entry> entries[4];
inline std::string prefixes[4];
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Prefix(U k,const char* prefix) {
    prefixes[k]=prefix;
    std::printf("%s\n",prefix);
}
inline void Token(U k,int value,const char* token) {
    entries[k].push_back({value,token});
    std::printf("%d %s\n",value,token);
}

template<class Driver> int Cases(int argc,char** argv) {
    Driver::Setup();
    const U n=argc>1 ? U(std::atoi(argv[1])):2048;
    for (U i=0;i<n;++i) {
        U k=i%4;
        const auto& es=entries[k];
        Check(!es.empty());
        const auto& e=es[i/4%es.size()];
        auto text=e.token;
        switch (i/4/es.size()%8) {
            case 1: text=prefixes[k]+text; break;
            case 2: for (auto& c:text) if (c>='A' && c<='Z') c=char(c+32); break;
            case 3: text+="|"+es.front().token; break;
            case 4: text+="?"; break;
            case 5: text=std::to_string(i%28); break;
            case 6: text=""; break;
        }
        int result=-1;
        bool ok=Driver::Lookup(k,text,result);
        std::printf("%u [%s] %u %d [%s]\n",k,text.c_str(),unsigned(ok),result,
                    Driver::Lexical(k,e.value).c_str());
    }
    Driver::Finish();
    return 0;
}
} // namespace effectenum
