#pragma once
#include "path_search.h"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <fcntl.h>
#include <io.h>
#include <vector>
#include <windows.h>

namespace navfilter {
using namespace pathsearch;
namespace fs=std::filesystem;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Out(U value) { std::fwrite(&value,sizeof value,1,stdout); }
struct Trial {
    std::vector<char> bytes;
    U passes;
    float distance,scale,limit;
    bool file;
    template<class T> void Put(T value) {
        auto* p=reinterpret_cast<const char*>(&value);
        bytes.insert(bytes.end(),p,p+sizeof value);
    }
    explicit Trial(U i) {
        U seed=0xb54560+i*7919;
        auto next=[&] { seed=1664525u*seed+1013904223;return seed>>8; };
        // Only the direct stream call can supply fresh stack slots for
        // both dimensions. Use the other tag for file-owner dispatch.
        file=i%58==0;
        auto w=std::uint16_t(i%1024==1?267:i%289==0?67:7+next()%19);
        auto h=std::uint16_t(i%1024==1?271:i%289==0?71:3+next()%17);
        U count=U(w)*h;
        const char* tag=i%29 ? i%7?"BIN0":"B123":"test";
        bytes.assign(tag,tag+5);
        Put(w);Put(h);Put(i%3?count:count+5);
        Put(next());
        for (unsigned j=0;j<count;++j) Put(B(i%7==1?255:i%5==0?next()%3:next()));
        passes=i%5;
        constexpr float radius[]{0.f,.0625f,1.f,1.25f,2.5f,3.787f,4.f};
        constexpr float factor[]{.25f,.05f,-.13f,.33f,.1f,NAN,1.f};
        distance=radius[next()%7];scale=factor[next()%7];limit=i%2?255.f:float(next()%254);
    }
};
template<class T> int Cases(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    fs::path cwd=fs::current_path();
    auto root=cwd/("navfilter_"+std::to_string(GetCurrentProcessId()));
    Check(fs::create_directory(root));
    fs::current_path(root);
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        Trial d(i);T t;
        Out(i);
        if (d.file) {
            std::ofstream f("input.cost",std::ios::binary);
            Check(bool(f.write(d.bytes.data(),d.bytes.size())));
        }
        t.Load(d);
        if (d.file) Check(fs::remove("input.cost"));
        t.Dump();
        if (d.bytes[0]=='B') { t.Apply(d);t.Dump(); }
    }
    fs::current_path(cwd);
    Check(fs::remove(root));
    return 0;
}
} // namespace navfilter
