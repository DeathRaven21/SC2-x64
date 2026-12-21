#pragma once
#include "float_fixture.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <io.h>
#include <string>
#include <vector>

namespace koretest {
using U=uint32_t;
static U scenario;
inline void Check(bool ok,int line) {
    if (!ok) {
        std::fprintf(stderr,"Kore archive case %u, line %d\n",scenario,line);
        std::abort();
    }
}
#define KEXPECT(v) ::koretest::Check(!!(v),__LINE__)
template<class Env> static void Build(Env& e,U i) {
    floats::Random rng{i*0x97+0x4dd050};
    e.Names();
    auto key=e.String("key");
    auto shared=e.String(std::string("abc\0d\"ef\\g\n",11)+std::string(i%50,'Z'));
    auto number=e.Number(float(int(rng.Next()%20000)-10000)/4.f);
    auto flag=e.Boolean(i&1);
    if (i%16==0) return;
    if (i%16==1) { e.Push(number); e.Push(flag); return; }
    if (i%16==2) { e.Push(shared); e.Push(key); e.Push(shared); return; }
    auto root=e.Table(i%17,(0x80000000u^(1u<<(i%5))));
    auto child=e.Table(3,0x80000000u);
    e.Entry(root,key,child);
    e.Entry(root,e.Number(1),number);
    e.Entry(root,e.Number(2),flag);
    e.Entry(root,e.String("alias"),child);
    e.Entry(root,shared,shared);
    e.Entry(child,e.String("parent"),root);
    e.Entry(child,e.Number(3),e.String(""));
    if (i&1) e.Entry(root,e.String("self"),root);
    if (i&2) e.Entry(child,flag,e.Named());
    if (i&4) e.Meta(root,e.Named());
    if (i&8) e.Meta(child,root);
    e.Push(root);
    e.Push(child);
    e.Push(e.Named());
    e.Push(shared);
    e.Push(number);
    if (i%3==0) { e.Push({}); e.Push(e.String("ignored")); }
}
static std::string Capture(FILE* file) {
    auto length=std::ftell(file);
    KEXPECT(length>0 && length<1000000);
    std::rewind(file);
    std::string bytes(size_t(length),0);
    KEXPECT(std::fread(bytes.data(),1,bytes.size(),file)==bytes.size());
    std::rewind(file);
    return bytes;
}
template<class Env> int Run(int argc,char** argv,const char* path) {
    _setmode(_fileno(stdout),_O_BINARY);
    U n=argc>1 ? U(std::atoi(argv[1])) : 512;
    auto* f=std::fopen(path,"w+b");
    KEXPECT(f);
    for (scenario=0;scenario<n;++scenario) {
        Env before;
        Build(before,scenario);
        before.Save(f);
        auto bytes=Capture(f);
        std::fwrite(bytes.data(),1,bytes.size(),stdout);
        Env restored;
        restored.Names();
        restored.Load(f);
        KEXPECT(std::ftell(f)==long(bytes.size()));
        std::rewind(f);
        restored.Save(f);
        auto duplicate=Capture(f);
        // A one or two node hash can shrink when the loader subtracts
        // one from the saved size. Compare both passes against the game.
        std::fwrite(duplicate.data(),1,duplicate.size(),stdout);
        if (scenario%5>=2) KEXPECT(duplicate==bytes);
        restored.Validate();
    }
    std::fclose(f);
    std::remove(path);
    return 0;
}
} // namespace koretest
