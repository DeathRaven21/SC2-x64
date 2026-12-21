#pragma once
#include "navschedule_fixture.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <windows.h>

namespace navsave {
using namespace navschedule;
namespace fs=std::filesystem;
using Arguments=std::vector<std::string>;

inline void Require(bool ok) { if (!ok) std::abort(); }

inline void EmitFile(const std::string& name) {
    std::ifstream f(name,std::ios::binary|std::ios::ate);
    Require(f && f.tellg()>=13);
    auto size=U(f.tellg());
    std::vector<char> bytes(size);
    f.seekg(0);
    Require(bool(f.read(bytes.data(),size)));
    Require(!std::memcmp(bytes.data(),"BIN0",5));
    f.close();
    Out(size);
    std::fwrite(bytes.data(),1,size,stdout);
    Require(fs::remove(name));
}

// The no-argument command always writes test.cost and test.paths. Use an
// isolated subdirectory so neither runner can overwrite other files.
template<class Driver> int Run(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    auto cwd=fs::current_path();
    auto temp=cwd/("navsave_"+std::to_string(GetCurrentProcessId()));
    Require(fs::create_directory(temp));
    fs::current_path(temp);
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        Scene d(i%12?i:2048+i);
        Driver world(d);
        if (i%17) {
            for (U j=0;j<d.initial;++j) world.Add(j,d.orders[j]);
            for (U t=0;t<i%13;++t) {
                if (t==3)
                    for (U j=0;j<d.initial;++j) if (d.drop>>j&1) world.Drop(j);
                if (t==5)
                    for (U j=d.initial;j<slots;++j) world.Add(j,d.orders[j]);
                world.Tick(t);
            }
        }
        Arguments args{"gpnav_Save"};
        switch (i%7) {
        case 1: args.push_back("wave");break;
        case 2: args.push_back("navigation dump long path");break;
        case 3: args.push_back("123456789012345");break;
        case 4: args.push_back("1234567890123456");break;
        case 5: args.push_back("");break;
        case 6: args.push_back("unused");args.push_back("extra");break;
        }
        auto name=args.size()==2?args[1]:"test";
        world.Save(args);
        Out(i);
        for (U id=0;id<slots;++id) Out(world.Active(id));
        Out(world.Active(~0u));
        EmitFile(name+".cost");
        EmitFile(name+".paths");
        Require(fs::is_empty(temp));
        for (U j=0;j<slots;++j) world.Drop(j);
    }
    fs::current_path(cwd);
    Require(fs::remove(temp));
    return 0;
}
} // namespace navsave
