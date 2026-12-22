#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace movielocal {
using U=std::uint32_t;
using Wide=std::uint64_t;
using Config=std::array<U,9>;
inline U trial,fault;
inline int status;
inline char filename[]="test/clip.usm",dest[32];
inline int source,binder,loader;
alignas(8) inline unsigned char workspace[80],bindwork[80];
inline Config defaults={0,16,16,2,16,0,16,16,256},custom;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"local file %u line %d\n",trial,line); std::abort(); }
}
inline void Trace(char op,Wide n=0) { std::printf("%c%llx ",op,(unsigned long long)n); }
inline void CheckConfig(const Config& cfg) { Check(cfg==((trial&1)?custom:defaults)); }
inline U WorkSize(const Config& cfg) { CheckConfig(cfg); Trace('W'); return 64; }
inline int Initialize(const Config& cfg,void* p,U n) {
    CheckConfig(cfg);
    Check(p==workspace && n==64);
    Trace('I');
    return fault==2 ? -1:0;
}
inline void* Allocate(U n,const char* name,U align) {
    Check(align==8);
    Trace('A',n);
    if (n==64) {
        Check(!std::strcmp(name,"CriSmp::CriFsLibWork"));
        return fault==1 ? nullptr:workspace;
    }
    Check(n==72 && !std::strcmp(name,"CriSmpMvFileReader: BndrWork"));
    return fault==5 ? nullptr:bindwork;
}
inline void Free(void* p) { Check(p==workspace || p==bindwork);Trace('F',p==workspace); }
inline void* Binder() { Trace('B'); return fault==3 ? nullptr:&binder; }
inline void* Loader() { Trace('L'); return fault==4 ? nullptr:&loader; }
inline void DestroyBinder(void* p) { Check(p==&binder); Trace('b'); }
inline void DestroyLoader(void* p) { Check(p==&loader); Trace('l'); }
inline void Mode(void* p,int mode) { Check(p==&loader && mode==2); Trace('m'); }
inline U BindBytes(void* p,const char* path) { Check(p==&binder && path==filename);Trace('Z');return 72; }
inline int Bind(void* p,void* src,const char* path,void* work,U bytes,U& id) {
    Check(p==&binder && src==&source && path==filename && work==bindwork && bytes==72);
    id=trial+701;
    Trace('G',id);
    return fault==6 ? 1:0;
}
inline int Bound(U id) { Check(id==trial+701); Trace('Q'); return status; }
inline void Unbind(U id) { Check(id==trial+701); Trace('U'); }
inline Wide Size(void* p,const char* path) { Check(p==&binder && path==filename);Trace('s');return ~Wide(trial*173); }
inline void Load(void* p,void* b,const char* path,Wide off,Wide n,void* out,Wide cap) {
    Check(p==&loader && b==&binder && path==filename && out==dest && n==cap);
    Trace('P',off);
    Trace('R',n);
}
inline int Loaded(void* p) { Check(p==&loader); Trace('q');return status; }
inline Wide LoadBytes(void* p) { Check(p==&loader);Trace('r');return (Wide(trial)<<36)+98; }

template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<n;++trial) {
        fault=trial%19;
        for (U i=0;i<9;++i) custom[i]=(trial+17*i)*543217;
        {
            T host;
            int ready=host.Init(trial&1 ? &custom:nullptr);
            Trace('i',U(ready));
            if (!ready) {
                Check(!host.Init(nullptr));
                host.End();
                if (host.Create()) {
                    host.State();
                    host.Open();
                    for (int s:{0,1,2,2}) {
                        status=s; Trace('o',host.OpenStatus());
                    }
                    host.State();
                    if (fault!=5 && fault!=6) {
                        for (U whence:{0u,1u,2u,41u}) {
                            host.Seek((Wide(trial)<<43)-73,whence);
                            host.Read((Wide(trial)<<35)+whence);
                            for (int s:{0,1,4,-1,2,2}) {
                                status=s; Trace('d',host.ReadStatus());
                                host.State();
                            }
                        }
                        status=-4; Trace('o',host.OpenStatus());
                        status=2; Trace('o',host.OpenStatus());
                        host.Close();
                        host.State();
                    }
                    host.Destroy();
                }
                host.End();
            }
        }
        std::puts("");
    }
    return 0;
}
} // namespace movielocal
