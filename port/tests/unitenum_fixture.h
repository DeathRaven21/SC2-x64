#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>
#include <vector>
#include "float_fixture.h"

namespace unitenum {
using U=std::uint32_t;
static U trial;
static void Check(bool ok) {
    if (!ok) { std::fprintf(stderr,"unitenum %u\n",trial);std::abort(); }
}
struct Pair { int value;std::string name; };
static constexpr U count=9,stored=5;
static std::vector<Pair> enums[count];
static void Type(U k,const char* name,const char* prefix,int size,int version) {
    std::printf("%u %s %s %d %d\n",k,name,prefix?prefix:"-",size,version);
}
static void Token(U k,int value,const char* name) {
    enums[k].push_back({value,name});
    std::printf("%x %s\n",unsigned(value),name);
}
static void Init();
static void Finish();
static std::string Lexical(U k,int value);
static bool Parse(U k,const std::string& text,int& out);
static void Serialize(FILE*,const std::vector<int>&);
static int Run(unsigned n,const char* path) {
    Init();
    static constexpr U lengths[count]={32,55,11,9,4,4,3,4,4};
    for (U k=0;k<count;++k) Check(enums[k].size()==lengths[k]);
    floats::Random random{0x18d2030};
    std::vector<int> values;
    for (trial=0;trial<n;++trial) {
        U k=trial%count;
        const auto& list=enums[k];
        const auto& item=list[trial/count%list.size()];
        std::string text=item.name;
        switch ((trial/count)%7) {
        case 0:
            if (k==1) text="UNITSTATE_"+text;
            if (k==4) text="FIRESTATE_"+text;
            break;
        case 1:text+="|"+list[random.Next()%list.size()].name;break;
        case 2:text+="|0x10";break;
        case 3:text+="Bad";break;
        case 4:text=std::to_string(random.Next()%257);break;
        case 5:
            for (auto& c:text) if (c>='A' && c<='Z') c=char(c+32);
            break;
        }
        int result=-81;
        const auto ok=Parse(k,text,result);
        std::printf("%s %d %d %s %s\n",text.c_str(),ok,result,Lexical(k,result).c_str(),
                    Lexical(k,item.value).c_str());
        values.push_back((trial/count)%2==0?item.value:int(random.Next()));
    }
    FILE* file=std::fopen(path,"w+b");
    Check(file);
    Serialize(file,values);
    std::rewind(file);
    for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
    Check(!std::ferror(file) && !std::fclose(file) && !std::remove(path));
    std::puts("");
    Finish();
    return 0;
}
} // namespace unitenum
