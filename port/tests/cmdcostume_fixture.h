#pragma once
#include "aniresource_fixture.h"
#include <cstring>

namespace cmdcostume {
using anires::U;
using anires::Check;
using Strings=std::vector<std::string>;

inline bool Query(const char* name) {
    std::printf("Q%s ",name);
    return std::strcmp(name,"UNIT")==0 || (std::strcmp(name,"ARMOR")==0 && anires::sequence&1);
}
inline int Costume(const char* name) {
    std::printf("C%s ",name);
    return std::strcmp(name,"skin/a")==0 ? 1 : std::strcmp(name,"mesh_with_a_long_id")==0?2:0;
}
inline int Set(const char* name) {
    std::printf("S%s ",name);
    return std::strcmp(name,"set/test")==0 ? 1 : std::strcmp(name,"emptyset")==0?2:0;
}
inline void Animation(const char* name,int first,const char* second,int last) {
    Check(!std::strcmp(name,"CostumeChange") && first==-1 && !second && last==-1);
    std::printf("A ");
}
inline void Refresh() { std::printf("R "); }
inline void Show(U n) { std::printf("%u ",n); }

struct Data {
    U layer;
    bool target,controller,animation,clear,refresh,noVector,mesh;
    Strings sets;
    explicit Data(U n)
        :layer((n>>1)&1),target(n%17!=3),controller(n%19!=5),animation(n&4),clear(n&8),
         refresh(n&16),noVector(n%13==2),mesh(n&32) {
        if (noVector || n%9==0) return;
        for (U i=0;i<=n%5;++i) {
            switch ((n+i)%5) {
            case 0: sets.emplace_back("UnresolvedLongSetName");break;
            case 1: sets.emplace_back("EmptySet");break;
            case 2: sets.emplace_back("SET\\Test");break;
            case 3: sets.emplace_back("set/test\0suffix",15);break;
            case 4: sets.emplace_back("SeT/TeSt");break;
            }
        }
    }
};

template<class Driver> int Cases(int argc,char** argv,const char* path) {
    U rounds=argc>1?U(std::atoi(argv[1])):1024;
    Driver::Init();
    for (U n=0;n<rounds;++n) {
        anires::sequence=n;
        Data d(n);
        Driver instance(d);
        instance.Run(d);
        FILE* file=std::fopen(path,"w+b");
        Check(file);
        instance.Save(file,n);
        std::rewind(file);
        for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
        std::rewind(file);
        instance.Load(file,n,d);
        Check(std::fgetc(file)==EOF);
        std::fclose(file);
        std::puts("");
    }
    Check(!std::remove(path));
    Driver::Finish();
    return 0;
}
} // namespace cmdcostume
