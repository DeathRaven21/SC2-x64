#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace abilityser {
inline std::string Key(int i) {
    std::string key=(i%3==0 ? "LONG\\ABILITY\\Resource\\" : "A/")+std::to_string(i);
    if (i%7==0) { key+='\0'; key+="ignored"; }
    if (i%13==0) key.clear();
    return key;
}
template<class Driver> int Run(int count,const char* path) {
    Driver d;
    FILE* f=std::fopen(path,"w+b");
    if (!f) return 2;
    d.Metadata();
    d.Save(f,count);
    std::rewind(f);
    for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
    std::putchar('\n');
    std::rewind(f);
    d.Load(f,count);
    if (std::fgetc(f)!=EOF) std::abort();
    std::fclose(f);
    std::remove(path);
    d.Drop();
    return 0;
}
} // namespace abilityser
