#pragma once
#include "navsave_fixture.h"

namespace navload {
using namespace navsave;
template<class T> void Write(std::ofstream& f,T v) {
    f.write(reinterpret_cast<const char*>(&v),sizeof v);
}
inline unsigned Id(unsigned i) { return i+1; }

inline unsigned Prepare(Scene& d,U i) {
    std::ofstream f("input.paths",std::ios::binary);
    Require(bool(f));
    f.write(i%7?"BIN0":"test",5);
    U routes=i%13,waves=i/2%7;
    if (i%29==0) waves=routes=0;
    if (i%41==40) routes=192; // cross a 4096-byte refill
    Write(f,routes);
    for (U j=0;j<routes;++j) {
        Write(f,Id(j));
        Write(f,int(d.Next()%0x20000)-0x10000);
        Write(f,int(d.Next()%0x20000)-0x10000);
        Write(f,float(int(d.Next()%512)-100)*.75f);
        for (unsigned bit=0;bit<4;++bit) Write(f,B(d.Next()));
        Write(f,j<waves?Id(j):0u);
    }
    Write(f,waves);
    for (U j=0;j<waves;++j) {
        Write(f,Id(j)); Write(f,std::uint16_t(d.Next()));
        Write(f,d.Next()%50);Write(f,d.Next());
        Write(f,B(d.Next()));Write(f,B(d.Next()));
        Write(f,d.Next());Write(f,d.Next());
    }
    Require(bool(f));
    return waves;
}
template<class T> int Run(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    auto cwd=fs::current_path();
    auto temp=cwd/("navload_"+std::to_string(GetCurrentProcessId()));
    Require(fs::create_directory(temp));
    fs::current_path(temp);
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Scene scene(i%2048);
        T manager(scene);
        Out(i);
        Out(manager.First());
        U waves=Prepare(scene,i);
        Out(manager.Load(i,!!waves));
        Out(manager.First());
        manager.Dump(false);
        for (U id=0;id<12;++id) Out(manager.Active(id));
        manager.Save();
        EmitFile("output.paths");
        Require(fs::remove("input.paths"));
    }
    fs::current_path(cwd);
    Require(fs::remove(temp));
    return 0;
}
} // namespace navload
