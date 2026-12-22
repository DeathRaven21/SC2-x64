#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace moviesound {
using U=std::uint32_t;
using Wide=std::uint64_t;
using Callback=U(*)(void*,unsigned,float* const*,unsigned);
inline U trial;
inline Callback current=nullptr;
inline void* context;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"moviesound %u line %d\n",trial,line); std::abort(); }
}
inline void Trace(char key,Wide n) { std::printf("%c%llu ",key,(unsigned long long)n); }
inline bool Create() { Trace('N',trial); return trial%11!=3; }
inline void Destroy() { Trace('D',current!=nullptr); current=nullptr; context=nullptr; }
inline void Attach(Callback fn,void* p) {
    Trace('C',fn!=nullptr); Check((fn!=nullptr)==(p!=nullptr));
    current=fn;
    context=p;
}
inline U Sample(void* p,U channels,float* const* planes,U frames) {
    Check(p==&trial);
    Trace('c',channels);
    Trace('f',frames);
    for (U i=0;i<channels;++i)
        for (U j=0;j<frames;++j) planes[i][j]=float(trial+10*i+20*j);
    return trial%23==7 ? 0xfffffff0u : (trial*7+channels)%(frames+1);
}
inline void Invoke(U channels,U frames) {
    float storage[6][72];
    float* planes[6];
    for (U i=0;i<6;++i) {
        planes[i]=storage[i];
        for (U j=0;j<72;++j) planes[i][j]=float(37*i-j);
    }
    if (current) Trace('F',current(context,channels,planes,frames));
    U checksum=0;
    for (const auto& values:storage) for (auto f:values) {
        U v;
        std::memcpy(&v,&f,sizeof v);
        checksum=checksum*7+v;
    }
    Trace('H',checksum);
}

template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<count;++trial) {
        T player;
        Trace('M',player.Format());
        if (trial%2) player.SetSamples(Sample,&trial);
        constexpr U rates[]={8000,11025,44100,48000,96000,192000};
        bool ok=player.Open(trial%8,trial%5,rates[trial%6]);
        Trace('O',ok);
        player.Start();
        player.Query();
        for (U k=0;k<8;++k) {
            if (k==1 || k==5) player.SetSamples(Sample,&trial);
            if (k==2 || k==6) player.Alternate();
            if (k==3 || k==4) player.Pause(k==3 ? 1 : (trial%2)*2);
            if (k==5) player.Start();
            if (k==6) player.SetSamples(nullptr,nullptr);
            if (k==7) player.Stop();
            Invoke(2+(trial+k)%5,(trial+11*k)%67);
            player.Query();
        }
        player.Close();
        player.Close();
        player.Start();
        player.Pause(1);
        player.Stop();
        player.Query();
        Check(current==nullptr);
        std::puts("");
    }
    return 0;
}
} // namespace moviesound
