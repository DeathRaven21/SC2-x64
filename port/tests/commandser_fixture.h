#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace cmdser {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U x) { std::printf("%x,",x); }
constexpr U count=7;
constexpr const char* setup=R"lua(
payload={42, 'a\000b', false}
payload[4]=payload
__serialize_name_for_object={}
__serialize_object_for_name={}
)lua";
constexpr const char* check=R"lua(
assert(loaded~=payload and loaded[1]==42 and loaded[2]=='a\000b')
assert(loaded[3]==false and loaded[4]==loaded)
)lua";
struct Sample {
    U k;
    U Mode() const { return k%5; }
    U Size() const { return Mode()==0 ? 1+(k/5)%5 : 1; }
    U Id(U i) const { return k*8+i+100; }
    U Seed(U i) const { return 0x973451f5u*(1+k*3+i); }
    U Participants(U i) const { return (k/3+i)%(count+1); }
    U Actor(U i,U j) const { return (i+k+j*5)%count; }
    std::string Data(U i) const { return std::string((k+i)%23,'\0')+std::to_string(Seed(i)); }
};

template<class T> int Cases(U n,const char* path) {
    T::Init();
    for (U i=0;i<n;++i) {
        T context;
        Sample s{i};
        FILE* file=std::fopen(path,"w+b");
        Check(file);
        context.Save(file,s);
        auto bytes=std::ftell(file);
        Check(bytes>0);
        std::rewind(file);
        for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
        std::rewind(file);
        context.Load(file,s);
        Check(std::ftell(file)==bytes);
        std::fclose(file);
        std::puts("");
    }
    std::remove(path);
    T::Finish();
    return 0;
}
} // namespace cmdser
