#pragma once
#include "fresh_spawn.h"
#include <initializer_list>

namespace freshscript {
using namespace freshproduction;

static void Drain(U sim,const Request&) {
    Call(0x76ce40,{},{Word(sim+0x9cc)});
    armycreate::Show(taskcounts32::Count(0x807da0));
}

template<class Trial,class Play> static void Test(const Trial& d,Play play) {
    HookJump(0xefdd2e,reinterpret_cast<void*>(runtime32::TypeName));
    bind32::EntitiesSession catalog(d.records.c_str());
    if (d.inputUnits || d.inputProps) ReadCatalog(catalog,d.inputUnits,d.inputProps);
    catalog.Publish();
    std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
    World w{Sample(0)};
    RunGame(w,d,catalog.rules,P(reinterpret_cast<void*>(FileInfo)),true,
            [&](U sim,const Request&){ play(sim,d); },0,Drain);
    Verify(!taskcounts32::Count(0x807da0));
}

template<class Trial,class Play>
int Cases(int argc,char** argv,std::initializer_list<U> forms,Play play,
          std::initializer_list<U> extra={}) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    Prepare();
    U first=Word(0x152933c);
    for (auto form:forms) Call(form);
    for (auto form:extra) Call(form);
    for (U p=Word(0x152933c);p!=first;p=Word(p+16))
        std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(p+4)),
                    reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
    int n=argc>1 ? std::atoi(argv[1]):16;
    for (int i=0;i<n;++i) Test(Trial(i),play);
    FinishSpawn();
    return 0;
}
} // namespace freshscript
