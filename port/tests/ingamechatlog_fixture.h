#pragma once
#include "ingamechat_fixture.h"
#include "float_fixture.h"

namespace ingamechat {
struct LogTrial : Trial {
    bool Chatting() const { return (i%5)==2; }
    bool Wrap() const { return (i%7)>1; }
    int Width() const { return 28+int((i*13)%70); }
    int Height(int id) const { return int((i*7+id)%62); }
    float Step() const {
        constexpr float dt[]{0,.15f,1.f,4.95f,5.f,6.f};
        return dt[(i/4)%6];
    }
    std::string Message(U j) const {
        constexpr const char* lines[]{"[Alpha] hey","","[Bravo] Long message for the popup",
            "[Charlie] 100% ready","[Delta] row one\nrow two","[Echo] end","[Zulu] A-B-C"};
        return lines[(i+3*j)%7];
    }
};
inline float Measure(const char* text) { return 4.f*std::strlen(text); }
inline void Sound(const char* cue) { std::printf(" cue{%s}",cue); }
inline void Snapshot(U timer,bool visible,bool group,bool popup,const char* pending) {
    std::printf(" [%x %u%u%u {%s}]",timer,unsigned(visible),unsigned(group),unsigned(popup),pending);
}
inline void Scroll(const char* text,U first,U count) {
    std::printf(" {%s}(%u %u)",text,first,count);
}
inline void Row(const char* line) { std::printf(" <%s>",line); }

template<class Backend> int LogCases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        LogTrial t{{i}};
        std::printf("%u",i);
        Backend subject(t);
        subject.Update(.125f);
        subject.Receive(t.Message(0));
        subject.Receive(t.Message(1));
        subject.Update(t.Step());
        subject.Update(.0625f);
        subject.Receive(t.Message(2));
        subject.Update(.125f);
        subject.Receive(t.Message(3));
        subject.Update(0);
        subject.Update(4.875f);
        subject.Update(.125f);
        subject.Update(5.f);
        std::putchar('\n');
    }
    return 0;
}
} // namespace ingamechat
