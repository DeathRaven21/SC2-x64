#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>

namespace rvector {
using U=std::uint32_t;
static U trial;
static void Check(bool ok) {
    if (!ok) { std::fprintf(stderr,"rvector %u\n",trial);std::abort(); }
}
static void Lexical(const std::string& s,const void* p,U count) {
    const std::string prefix="vector<string> at 0x";
    Check(s.compare(0,prefix.size(),prefix)==0);
    char* after;
    Check(std::strtoull(s.c_str()+prefix.size(),&after,16)==reinterpret_cast<std::uintptr_t>(p));
    Check(", size="+std::to_string(count)==after);
    std::printf("%s<ptr>%s\n",prefix.c_str(),after);
}
static std::string Sample(U i,U j) {
    if (j==0 && i%2) return {};
    std::string s((i*3+j*11)%33,char('A'+j%26));
    if (s.size()>4 && !(j%3)) s[4]=0;
    return s+"\xc3\xa9"+std::to_string(i^j);
}
static void Init();
static void Finish();
static void RoundTrip(FILE*,U);

static int Run(U n,const char* path) {
    Init();
    FILE* f=std::fopen(path,"w+b");
    Check(f!=nullptr);
    RoundTrip(f,n);
    std::rewind(f);
    for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
    Check(!std::ferror(f) && !std::fclose(f));
    Check(!std::remove(path));
    std::puts("");
    Finish();
    return 0;
}
} // namespace rvector
