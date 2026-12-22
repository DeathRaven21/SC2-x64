#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace transmission {
using U=std::uint32_t;
inline U Bits(float value) { U bits;std::memcpy(&bits,&value,4);return bits; }
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"transmission %d\n",line);std::abort(); }
}
inline constexpr const char* controls[]{"pip_head","label_dialog","label_name","speaker_movie"};
inline unsigned Lines(const std::string& s) { return unsigned((s.size()+4)/5); }
inline void Load(const char* alias,const char* name) {
    std::printf(" load(%s,%s)",alias,name);
}
inline void Preload(const char* path) { std::printf(" p(%s)",path); }
inline void Evict(const char* path) { std::printf(" e(%s)",path); }
inline void Visible(bool shown) { std::printf(" v%u",shown); }
inline void Acquire(const char* voice) { std::printf(" q(%s)",voice); }
inline void Play() { std::printf(" voice"); }
inline void Remove(const char* name) { std::printf(" remove(%s)",name); }
struct Case {
    U n;
    int Height() const { return int(n%5)*8+7; }
    bool Initial() const { return n%2; }
    bool Active() const { return n%3!=0; }
    bool HasMovie() const { return n%13!=0; }
    bool HasVoice() const { return n%3!=1; }
    bool Controller() const { return n%4<2; }
    bool Loop() const { return n%5==2; }
    std::string Display() const {
        constexpr const char* files[]{"intro.usm","fail","a/b.c","/movies/long_pip_file.ext","","  "," /data/tag "};
        constexpr const char* lines[]{"[Commander]: Ready","{Doctor}: Test: two",
            "[[A}{B]]: This is a long dialogue line to check the speed","Silent","X:","A:Z",": hello",
            "Q","{X}[]: Normal [text] with {brackets}.",""};
        constexpr const char* length[]{"0","0.25","1.0","-2.75","0.625","1.125"};
        return std::string("assert(select('#',DisplayPIP('")+files[n%7]+"','/bank/','cue',"+
                length[n%6]+","+(n&1?"1.75":"-3.25")+",'"+lines[(n/3)%10]+"'))==0)";
    }
};
inline void Inspect(bool shown,bool visible,bool pending,U seconds,int extra,
                    const char* name,const char* dialog,bool scroll,U speed,const char* file,bool playing) {
    std::printf(" [%u%u%u %08x %d (%s|%s) %u/%08x %s/%u]",
                shown,visible,pending,seconds,extra,name,dialog,scroll,speed,file,playing);
}
template<class Probe> int Run(int argc,char** argv) {
    U trials=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<trials;++i) {
        Case c{i};
        std::printf("%u",i);
        Probe p(c);
        if (i%2==0) p.Run("function LOC(s) return '<'..s..'>' end");
        p.Run(c.Display());                                                   // no scene
        p.Run("PreloadPIP({'z.abc',false,'',' a.ext ','\t','B','a.tif',3,'a.tif'})");
        p.Run("PreloadPIP(false)");
        p.Init();
        p.Inspect();
        p.Run("PreloadPIP({x='hero.avi',y='entry.usm',n='movie'})");
        p.Run(c.Display());
        p.Inspect();
        p.Tick(.5f);
        if (i%3==0) p.Show(true);
        if (i%5==0) p.Run("DisplayPIP('second','bank','cue',0.5,2,'A: B')");
        p.Inspect();
        if (i%11!=3) {
            p.Finish();
            for (int j=0;j<6;++j) {
                p.Tick(.375f);
                p.Inspect();
            }
            p.Show(false);
            if (i%4==0) {
                p.Run("DisplayPIP('third','x','y',0.125,5,'[New]: Short')");
                p.Finish();
                p.Tick(.5f);
                p.Inspect();
            }
        }
        if (i%3==1) p.Run("PreloadPIP({})");
        // The iterator helpers compare bytes and do not stop at embedded zeros.
        char input[49]{},output[49]{};
        U length=i%49,found=0,copied=0;
        for (U j=0;j<length;++j) input[j]=char((i+j*13)%9);
        Probe::Filter(input,length,char(i%13),output,found,copied);
        std::printf(" filter %u %u ",found,copied);
        for (U j=0;j<copied;++j) std::printf("%x",unsigned(output[j]));
        p.Close();
        std::puts("");
    }
    return 0;
}
} // namespace transmission
