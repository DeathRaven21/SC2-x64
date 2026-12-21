#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace scrprefs {
using U=std::uint32_t;
using Values=std::vector<std::string>;
static Values values;
static bool hasFile;
static void Check(bool b) { if (!b) std::abort(); }
static void Read(const std::string& key) {
    Check(key=="Options.Debug.Breakpoints");
    std::putchar('r');
}
static void Write(const std::string& key,const Values& v) {
    Check(key=="Options.Debug.Breakpoints");
    values=v;
    std::putchar('w');
    for (auto& s:v) std::printf("|%s",s.c_str());
}
static void Saved() { Check(hasFile);std::putchar('!'); }
static void Start();
static void Finish();
static void Act(U op,const std::string& name,int line,bool enable);
static void Show(const std::string&);
static int Run(unsigned count) {
    Start();
    const char* paths[]={"","a","A","@file.lua","/mods/test/lua/x123456789.lua","/mods/test/lua/y123456789.lua"};
    values={"disabled:1:a","enabled:1:a","broken","enabled:17:A","disabled:5:@file.lua",
            "enabled:0:/mods/test/lua/x123456789.lua","enabled:-8:A","enabled:1:A"};
    U random=0x5e0a8201u;
    auto Next=[&] { return random=random*1664525u+1013904223u; };
    for (unsigned i=0;i<count;++i) {
        U n=Next()>>8;
        U op=i%113==0?6:i%109==0?5:i%17==2?3:i%13==7?7:(n%6<3?0:(n%6==3?1:2));
        int line=int((Next()>>16)%11)-5;
        auto path=paths[(Next()>>8)%6];
        bool enable=(Next()&0x400)!=0;
        hasFile=(Next()&0x4000)!=0;
        std::printf("%u ",i);
        Act(op,path,line,enable);
        Show(path);
        Show(paths[(i+1)%6]);
        std::putchar('\n');
        if (i%113==112)
            values={"disabled:1:a","enabled:9:A","disabled:0:/mods/test/lua/y123456789.lua"};
    }
    Finish();
    return 0;
}
} // namespace scrprefs
