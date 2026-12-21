#pragma once
#include "float_fixture.h"
#include <string>

namespace launch {
using U=std::uint32_t;
using floats::Print;
static U trial;
static std::int64_t counter=1000000;
static std::int64_t SampleTime() {
    auto result=counter;
    counter+=trial%3==1 ? 0x100000012ll : 31+trial*77;
    return result;
}
static void Check(bool ok) {
    if (!ok) { std::fprintf(stderr,"launch %u\n",trial); std::abort(); }
}
static std::string Text(U i) {
    std::string result((trial*17+i*5)%53,char('A'+i%26));
    if ((trial+i)%2 && result.size()>4) result[2]=0;
    return result;
}
static void String(const std::string& s) {
    std::printf("%zu ",s.size());
    for (unsigned char c:s) std::printf("%02x",unsigned(c));
    std::putchar(' ');
}
static U Armies() { return trial*7%17; }
static U Teams() { return trial*11%9; }
static U Players() { return trial%7; }
static void Lexical(const std::string& text,const void* address) {
    const std::string prefix="vector<ArmyLaunchInfo> at 0x";
    Check(text.compare(0,prefix.size(),prefix)==0);
    char* after=nullptr;
    Check(std::strtoull(text.c_str()+prefix.size(),&after,16)==std::uintptr_t(address));
    Check(", size="+std::to_string(Armies())==after);
}
static U Source(U i,U j) { return (trial*21+i*64+j*39)%800; }

template<class Driver> int Run(int argc,char** argv,const char* path) {
    U count=argc>1 ? U(std::atoi(argv[1])) : 256;
    Driver::Init();
    auto f=std::fopen(path,"w+b");
    Check(f);
    for (trial=0;trial<count;++trial) {
        std::rewind(f);
        Driver input;
        input.Fill();
        input.Describe();
        input.Restart();
        input.Save(f);
        auto end=std::ftell(f);
        Check(end>=0);
        std::rewind(f);
        for (long i=0;i<end;++i) {
            int c=std::fgetc(f);
            Check(c!=EOF);
            std::printf("%02x",c);
        }
        std::rewind(f);
        Driver loaded;
        loaded.Fill();
        loaded.PrepareLoad(input);
        loaded.Load(f);
        loaded.Describe();
        std::putchar('\n');
    }
    Check(!std::ferror(f) && !std::fclose(f));
    Check(!std::remove(path));
    return 0;
}
} // namespace launch
