#pragma once
#include "float_fixture.h"
#include <string>

using U = uint32_t;
static U helpers;
static void Check(bool ok) { if (!ok) std::abort(); }
static void Type(const char* name,bool initialized,U version,bool indexed,bool load,bool save) {
    std::printf("%s %d %u %d %d %d\n",name,int(initialized),version,int(indexed),int(load),int(save));
}

static void Lexical(const std::string& text,const void* words,U n) {
    const std::string prefix="fastvector<unsigned int> at 0x";
    Check(text.compare(0,prefix.size(),prefix)==0);
    char* after;
    auto address=std::strtoull(text.c_str()+prefix.size(),&after,16);
    Check(address==reinterpret_cast<uintptr_t>(words));
    Check(", size="+std::to_string(n)==after);
    std::printf("%s<ptr>%s\n",prefix.c_str(),after);
}

struct Record {
    U first,words[128];
    U n;
    explicit Record(U i) {
        static constexpr U lengths[]{0,1,2,3,1,0,32,9,128,2,64,4,0,12,2};
        floats::Random random{0x98325a83u+i};
        n=i<15 ? lengths[i] : random.Next()%65;
        first=random.Next();
        for (U j=0; j<n; ++j) {
            words[j]=random.Next();
            if (!(i%11) || (!j && i%4==0) || (j+1==n && i%3==0)) words[j]=0;
        }
    }
};

static void Bytes(FILE* f) {
    Check(!std::fflush(f));
    std::rewind(f);
    static constexpr char digits[]="0123456789abcdef";
    int c;
    while ((c=std::fgetc(f))!=EOF) {
        std::putchar(digits[c>>4]);
        std::putchar(digits[c&15]);
    }
    Check(!std::ferror(f));
    std::putchar('\n');
    std::rewind(f);
}
