#pragma once
#include <string>
#include <cstdio>
#include <cstdlib>

namespace languagetest {
inline void Require(bool value) { if (!value) std::abort(); }
inline void Print(int subtitle,int track,bool wrap,const std::string& language) {
    std::printf("%d %d %d %u %s\n",subtitle,track,int(wrap),unsigned(language.size()),language.c_str());
}
constexpr char Init[]=R"(
function test(n)
    assert(IsXbox()==false and select('#',IsXbox(1))==1)
    assert(select('#',AudioSetLanguage('us'))==0 and select('#',HasLocalizedVO('us'))==0)
    local args={17,-9.9,'-12.25',0,1/3,0x100,2^31,{},false,true,'',2^40,'bad','0x123'}
    local a=args[1+n%15]
    local b=args[1+(n*7+5)%15]
    local key=({'us','de','jp','',n,string.rep('x',n%81),'it'..string.char(0)..'abc'})[1+n%7]
    assert(select('#',UISetLanguageId(key,0))==0)
    if n%17==0 then
        UISetMovieSubtitleChannel()
        UISetMovieAudioTrack()
        UISetEnableWhitespaceWordWrap()
    else
        assert(select('#',UISetMovieSubtitleChannel(a,'extra'))==0)
        assert(select('#',UISetMovieAudioTrack(b))==0)
        assert(select('#',UISetEnableWhitespaceWordWrap(a))==0)
    end
end
)";
template<class Engine> int Run(int argc,char** argv) {
    Engine sim;
    sim.Show();
    sim.Run(Init);
    sim.Direct();
    int count=argc>1?std::atoi(argv[1]):1024;
    for (int i=0;i<count;++i) {
        sim.Run(("test("+std::to_string(i)+")").c_str());
        sim.Show();
        if (i%5==0) {
            sim.Set(i-31,13-i,!!(i&1));
            sim.Show();
        }
    }
    sim.User();
    return 0;
}
} // namespace languagetest
