#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

namespace moviemixer {
using U=std::uint32_t;
inline U trial,mode,pass;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"movie mixer %u line %d\n",trial,line);std::abort(); }
}
inline void Event(char tag) { std::putchar(tag); }
inline U Rate() { return trial%2?48000:44100; }
inline int Args(const char** out) {
    int n=0;
    out[n++]="movie";
    if (mode==2) out[n++]="/NoCriAudio";
    if (trial%3!=2) out[n++]="/CRIreport";
    if (mode>=8) {
        out[n++]="/cridecodebuffersize";
        out[n++]=trial%3?"4751":"3516";
        out[n++]="/crisamplesize";
        out[n++]=mode==8?"120":mode==9?"0":mode==10?"2127":mode==11?"32769":"1600";
    }
    return n;
}
inline bool Available() { Event('A');return mode>1; }
inline bool Create(U flags,U length,U channels,U rate,U format,U decode) {
    Check(flags==0x4ca && length==0x8000000 && channels==2 && rate==Rate() && format==2);
    Check(decode==(mode>=8?(trial%3?4751u:3516u):2048u));
    Event('C');return mode!=3;
}
inline bool Play(int index,bool paused) {
    Check(index==-1 && !paused);
    Event('P');return mode!=4;
}
inline bool Category(const char* name) { Check(!std::strcmp(name,"VO")); Event('V');return mode!=5; }
inline bool Group() { Event('G');return mode!=6; }
inline void Pause(bool channel,bool paused) {
    Event(channel?(paused?'Y':'N'):(paused?'y':'n'));
}
inline bool IsVirtual() { Event('Q');return mode==11 || mode==12; }
inline void Mix(U* values) {
    Event('M');
    for (U j=0;j<19;++j) {
        Check(values[j]==0);
        values[j]=trial*8863+135*j;
    }
}
inline bool Set(const U* values) {
    Event('R');
    for (U j=0;j<19;++j) {
        auto v=trial*8863+135*j;
        if (j==2) v=U(-10000);
        if (j==17) v|=0xf0;
        Check(values[j]==v);
    }
    return mode!=7;
}
inline void Log(const char* text) { std::printf("[%s]",text); }
inline U Samples(void* context,unsigned channels,float*const* planes,unsigned frames) {
    Check(context==&pass && channels==2 && frames<=0x8000);
    ++pass;
    std::printf("S%u ",frames);
    for (U j=0;j<frames;++j) {
        planes[0][j]=float(int((trial*37+j*111+pass)%576)-300)/255;
        planes[1][j]=float(int((trial*11+j*71+pass)%512)-256)/256;
    }
    if (mode==11) return frames;
    return pass%3?frames:frames/2;
}

template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    std::vector<unsigned char> output(0x10200);
    for (trial=0;trial<count;++trial) {
        mode=trial%16;
        pass=0;
        {
            Driver driver;
            if (driver.Ready()) {
                auto read=[&](U bytes) {
                    std::memset(output.data(),0xa5,bytes+2);
                    driver.Read(output.data()+1,bytes);
                    U h=0;
                    for (U j=0;j<bytes;++j) h=h*31+output[j+1];
                    Check(output[0]==0xa5 && output[bytes+1]==0xa5);
                    std::printf("R%x/%d ",h,driver.Buffered());
                };
                driver.SetRate(Rate());
                driver.Reset();
                read(17);
                driver.Bind(true);
                driver.Start();
                for (U j=0;j<7;++j) {
                    if (j==2) driver.Virtual(2,1);
                    if (j==3) {
                        read(mode==11 ? 1025 : 31+trial%2000);
                        driver.Virtual(1,1);
                    }
                    if (j==4) driver.Virtual(1,-1);
                    if (j==5) driver.Stop();
                    if (j==6) driver.Bind(false);
                    driver.Tick();
                    if (j==5) read(65793);
                }
                read(163);
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace moviemixer
