#pragma once
#include "aniresource_fixture.h"
namespace cmdarchive {
using anires::U;
using anires::Check;
inline bool HasRoot(U n) { return n%6>=2; }
inline bool HasStage(U n) { return n%6!=0 && n%6!=2; }
inline bool Child(U n) { return n%6>=4; }
inline bool Waiting(U n) { return n%3==2; }
inline unsigned Mode(U n) { return (n/6)%3; }
inline int TaskValue(U n) { return int(n*34931u+11403); }

template<class Driver> int Cases(U rounds,const char* path) {
    Driver::Init();
    for (U i=0;i<rounds;++i) {
        anires::sequence=i;
        FILE* file=std::fopen(path,"w+b");
        Check(file);
        {
            Driver source;
            source.Save(file,i);
        }
        std::rewind(file);
        for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
        std::rewind(file);
        {
            Driver destination;
            destination.Load(file,i);
        }
        Check(std::fgetc(file)==EOF);
        std::fclose(file);
        std::puts("");
        Driver::CheckClean();
    }
    Check(!std::remove(path));
    Driver::Finish();
    return 0;
}
} // namespace cmdarchive
