#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace displayopts {
using U=std::uint32_t;
inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"display options line %d\n",line);std::abort(); }
}
inline void Alias(const char* name) { std::printf("[%s]",name); }
inline void Flags(bool maximize,bool safe) { std::printf(" M%d S%d",int(maximize),int(safe)); }
inline void Result(bool ok) { std::printf(" %d",int(ok)); }
inline void Element(const char* text) { std::printf("(%s)",text); }

struct Arguments {
    std::vector<std::string> values{"app"};
    std::vector<const char*> argv;
    explicit Arguments(U i) {
        static const char* marks[]{"/","-","+","\\"};
        static const char* dual[]{"dual","multi","two"};
        static const char* head[]{"head","monitor","mon","display"};
        static const char* window[]{"windowed","window","size"};
        static const char* numbers[]{"1280","720","0","-1","1024x","  256","n/a","0016","",
                                     "00000000000000000041"};
        std::string prefix=marks[i%4];
        std::string compound=std::string(dual[(i/4)%3])+head[(i/12)%4];
        auto add=[&](std::string key,U n) {
            if (i&512) for (char& c:key) if (c>='a' && c<='z') c=char(c-'a'+'A');
            values.push_back(key);
            for (U j=0;j<n;++j) values.push_back(numbers[(i/19+j)%10]);
        };
        switch ((i/48)%10) {
        case 0: add(prefix+compound,2);break;
        case 1: add(prefix+compound,4);break;
        case 2: add(prefix+"fullscreen",2);break;
        case 3: add(prefix+window[(i/4)%3],2);break;
        case 4: add(prefix+"adapter",1);break;
        case 5: add(prefix+(i&4?"maximize":"maximized"),0);break;
        case 6: add(prefix+(i&4?"safe":"safemode"),0);break;
        case 7: add(prefix+compound,1);break;
        case 8: add(prefix+window[(i/4)%3],0);break;
        default: add(":"+compound,4);break;
        }
        if (i&1024) {
            values.insert(values.begin()+1,{"-multidisplay","1280","800","-adapter","3",
                                             "+windowed","400","300","/size","1600","900"});
            add("/adapter",1);
            add("/dualhead",2);
            add("/fullscreen",2);
        }
        if (i&2048) {
            add("+maximize",0);
            add("\\SafeMode",0);
            add("/window",2);
            add("/window",2);
        }
        for (auto& value:values) argv.push_back(value.c_str());
    }
};
template<class T> int Run(int argc,char** argv) {
    T target;
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        Arguments input(i);
        std::printf("%u",i);
        target.Query(int(input.argv.size()),input.argv.data());
        std::putchar('\n');
    }
    return 0;
}
} // namespace displayopts
