#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace movieplay {
using U=unsigned;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"movie playback %d\n",line); std::abort(); }
}
inline U trial;
inline bool Controller() { return trial&1; }
inline bool Blocked() { return trial&2; }
inline bool CanSkip() { return trial&4; }
inline bool InitialPause() { return trial&8; }
inline void Pause(bool flag) { std::printf(" p%d",flag); }
inline void Visible(bool value) { std::printf(" v%d",value); }
inline void Muted(const char* group) { std::printf(" m[%s]",group); }
inline void Command(const char* key) { std::printf(" k[%s]",key); }
inline void Done() { std::printf(" done"); }
inline void Show(unsigned index,unsigned count,bool skip,bool visible,bool active,bool done,
                 bool playing,bool label,bool keyboard,bool cursor,bool dirty,bool bound) {
    std::printf(" %u.%u.%d%d%d%d%d%d%d%d%d%d",index,count,skip,visible,active,done,
                playing,label,keyboard,cursor,dirty,bound);
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        {
            Probe probe;
            probe.Initialize();
            probe.Eval("assert(not UIAreMoviesFinished())");
            probe.Set(true);
            probe.Eval("assert(UIAreMoviesFinished());assert(not UIAreMoviesFinished())");
            bool first=trial&16;
            probe.Subtitles(first);
            probe.Show();
            probe.Eval(first?"UIMoviePlaybackEnableSubtitles(false)":"UIMoviePlaybackEnableSubtitles(true)");
            if (trial&32) probe.Add("prefix.usm");
            static constexpr const char* paths[]={"intro.usm","fail","a,b, c","a,,b,",
                ",short,","/movies/long_name_here.usm",",","last,/movies/secondary.usm"};
            std::string play=std::string("PlayMovies('")+paths[trial%8]+"',"+(CanSkip()?"true":"false")+")";
            probe.Eval(play);
            probe.Show();
            probe.Tick();
            probe.Show();
            if (probe.Visible()) {
                probe.Press(11,65);
                probe.Show();
                probe.Press(trial&64?11:7,27);
                probe.Show();
                if (CanSkip()) probe.Eval("assert(UIAreMoviesFinished())");
                else probe.Eval("assert(not UIAreMoviesFinished())");
            }
            for (int step=0;step<8 && probe.Visible();++step) {
                if (step&1) probe.Stop();
                probe.Tick();
                probe.Show();
            }
            Check(!probe.Visible());
            probe.Eval("assert(UIAreMoviesFinished());assert(not UIAreMoviesFinished())");
            probe.Show();
            probe.Eval("PlayMovies('last,second',0)");
            probe.Tick();
            probe.Hide();
            probe.Show();
            probe.Shutdown();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace movieplay
