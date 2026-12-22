#pragma once
#include "path_search.h"
#include <filesystem>
#include <fstream>
#include <fcntl.h>
#include <io.h>
#include <vector>
#include <windows.h>

namespace navfieldio {
using namespace pathsearch;
namespace fs=std::filesystem;
using Buffer=std::vector<char>;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Out(U value) { std::fwrite(&value,sizeof value,1,stdout); }
inline void Body(const void* p,U n) { if (n) std::fwrite(p,1,n,stdout); }
template<class T> void Put(Buffer& b,T x) {
    auto p=reinterpret_cast<const char*>(&x);
    b.insert(b.end(),p,p+sizeof x);
}
struct Data {
    Cell origin;
    U id,flags,w,h,goal;
    Buffer dirs,costs;
    std::vector<Cell> probes;
    explicit Data(unsigned i) {
        U seed=0xb56eb0+i*7919;
        auto next=[&] { seed=seed*1664525u+1013904223u;return seed>>8; };
        origin=Point(int(next()%201)-100,int(next()%201)-100);
        id=next();flags=next()&255;goal=next();
        w=i%251==0?265:1+next()%23;
        h=i%251==0?259:1+next()%19;
        if (i%17==0) w=0;
        const char* tag=i%5?"BIN0":"test";
        dirs.assign(tag,tag+5);
        Put(dirs,std::uint16_t(w));Put(dirs,std::uint16_t(h));
        costs=dirs;
        for (unsigned j=0;j<w*h;++j) {
            Put(dirs,B(next()));
            Put(costs,std::uint16_t(j%3==0?65535:next()));Put(costs,B(next()));
        }
        unsigned n=i%7 ? next()%33:0;
        Put(costs,next()%(n+1));Put(costs,n);
        for (unsigned j=0;j<n;++j) Put(costs,next()%(w*h+1));
        for (unsigned j=0;j<16 && w && h;++j)
            probes.push_back(Point(origin.x+next()%w,origin.z+next()%h));
    }
};
inline void File(const char* name,const Buffer& b) {
    std::ofstream f(name,std::ios::binary);
    Check(bool(f.write(b.data(),b.size())));
}
inline void OutputFile(const char* name) {
    std::ifstream f(name,std::ios::binary|std::ios::ate);
    Check(bool(f));
    Buffer b(std::size_t(f.tellg()));
    f.seekg(0);Check(bool(f.read(b.data(),b.size())));
    Out(b.size());Body(b.data(),b.size());
    f.close();Check(fs::remove(name));
}
template<class T> int Cases(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    auto cwd=fs::current_path();
    auto root=cwd/("navfieldio_"+std::to_string(GetCurrentProcessId()));
    Check(fs::create_directory(root));fs::current_path(root);
    U n=argc>1?U(std::atoi(argv[1])):2048;
    for (U i=0;i<n;++i) {
        Out(i);
        Data d(i);
        T t(d);
        bool file=i%43==0 || i==251;
        if (i%3==0) t.Read(Data(i+13),false);
        if (file) { File("data.dir",d.dirs);File("data.fld",d.costs); }
        t.Read(d,file);t.Dump(d);t.Write(d,file);
        if (file) { OutputFile("data.dir");OutputFile("data.fld"); }
    }
    fs::current_path(cwd);Check(fs::remove(root));
    return 0;
}
} // namespace navfieldio
