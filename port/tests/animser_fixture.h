#pragma once
#include "animbp_fixture.h"

namespace animtest {
inline std::string ArchiveName(int i,bool pack) {
    return std::string(i%2 ? "Long\\Folder\\ANIMATIONS\\" : "/")+(pack ? "PACK" : "RAW")+std::to_string(i);
}
template<class Driver> int Archives(int n,const char* path) {
    Driver d;
    d.Helpers();
    FILE* file=std::fopen(path,"w+b");
    Check(file);
    d.Save(file,n);
    std::rewind(file);
    for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
    std::puts("");
    std::rewind(file);
    d.Load(file,n);
    Check(std::fgetc(file)==EOF);
    std::fclose(file);
    Check(!std::remove(path));
    d.Drop();
    return 0;
}
} // namespace animtest
