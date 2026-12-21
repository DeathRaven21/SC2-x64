#pragma once
#include "float_fixture.h"
#include <string>
#include <vector>

namespace skirmishenum {
using U=uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Item { std::string name; int value; };
struct Info { std::string prefix; std::vector<Item> names; };
inline Info info[13];
inline void Describe(U index,const char* name,const char* prefix,int size,int version) {
    if (prefix) info[index].prefix=prefix;
    std::printf("%s %s %d %d\n",name,prefix?prefix:"-",size,version);
}
inline void Token(U index,const char* name,int value) {
    info[index].names.push_back({name,value});
    std::printf("%s=%d\n",name,value);
}

template<class Session>
int Run(int argc,char** argv,const char* path) {
    Session::Setup();
    U count=argc>1 ? U(std::atoi(argv[1])):2048;
    auto* file=std::fopen(path,"w+b");
    if (!file) return 2;
    for (int i=-2;i<42;++i) std::printf("%d [%s]\n",i,Session::Task(i).c_str());
    floats::Random random{0x92ec80};
    std::vector<int> values;
    for (U trial=0;trial<count;++trial) {
        U k=trial%13;
        const auto& type=info[k];
        const auto& list=type.names;
        auto item=list.empty()?Item{"-8",-8}:list[(trial/13)%list.size()];
        std::string s=item.name;
        switch (random.Next()%8) {
            case 0: s=type.prefix+s; break;
            case 1: s+=std::string("|")+type.prefix+item.name; break;
            case 2: s+="|0x10"; break;
            case 3: s=std::to_string(int(random.Next()%300)-50); break;
            case 4: s+="|Bad"; break;
            case 5: for (char& c:s) if (c>='A'&&c<='Z') c=char(c+32); break;
            case 6: s=type.prefix+"5"; break;
            default: break;
        }
        int v=-177;
        bool ok=Session::Parse(k,s,v);
        std::printf("%u %s %d %d %s %s\n",k,s.c_str(),ok,v,
                    Session::Lexical(k,v).c_str(),Session::Lexical(k,item.value).c_str());
        values.push_back(trial%3 ? item.value : int(random.Next()));
    }
    Session::Serialize(file,values);
    std::rewind(file);
    for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
    Check(!std::ferror(file) && !std::fclose(file) && !std::remove(path));
    std::putchar('\n');
    Session::Finish();
    return 0;
}
} // namespace skirmishenum
