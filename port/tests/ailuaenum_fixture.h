#pragma once
#include "float_fixture.h"
#include <string>
#include <vector>

namespace aienum {
using U=uint32_t;
constexpr U count=10;
struct Entry { int value; std::string text; };
inline std::vector<Entry> entries[count];
inline std::string prefixes[count];
inline void Check(bool ok) {
    if (!ok) std::abort();
}
inline void Prefix(U i,const char* prefix) {
    prefixes[i]=prefix ? prefix : "";
    std::printf("prefix=%s\n",prefixes[i].c_str());
}
inline void Token(U i,int value,const char* name) {
    entries[i].push_back({value,name});
    std::printf("%d=%s\n",value,name);
}

template<class Driver> int Run(int argc,char** argv,const char* path) {
    Driver::Setup();
    U n=argc>1 ? U(std::atoi(argv[1])) : 2048;
    std::vector<int> values;
    floats::Random rng{0x64e260};
    for (U trial=0;trial<n;++trial) {
        U i=trial%count;
        const auto& items=entries[i];
        Check(!items.empty());
        auto& item=items[(trial/count)%items.size()];
        auto text=item.text;
        switch (rng.Next()%8) {
            case 0: text=prefixes[i]+text; break;
            case 1: text+="|"+items[rng.Next()%items.size()].text; break;
            case 2: text+="|bad"; break;
            case 3: text=std::to_string(int(rng.Next()%300)-75); break;
            case 4: text+="|0x10"; break;
            case 5: for (auto& c:text) if (c>='A' && c<='Z') c=char(c+32); break;
        }
        int v=-123;
        bool ok=Driver::Parse(i,text,v);
        std::printf("%u %s %u %d %s %s\n",i,text.c_str(),unsigned(ok),v,
                    Driver::Lexical(i,v).c_str(),Driver::Lexical(i,item.value).c_str());
        if (i!=4) values.push_back(trial%3 ? item.value : int(rng.Next()));
    }
    FILE* file=std::fopen(path,"w+b");
    if (!file) return 2;
    Driver::Archives(file,values);
    std::rewind(file);
    for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
    Check(!std::ferror(file) && !std::fclose(file) && !std::remove(path));
    std::puts("");
    Driver::Finish();
    return 0;
}
inline U SlotFor(U index) { U t=index%(count-1); return t>=4 ? t+1 : t; }
} // namespace aienum
