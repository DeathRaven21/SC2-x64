#pragma once
#include "scgameowner_fixture.h"

namespace scgamechat {
using scgameowner::Check;
using scgameowner::U;
struct Trial {
    U i;
    bool Log() const { return i%7!=1; }
    bool Summary() const { return i%5!=1; }
    bool Scene() const { return i%11!=3; }
    bool Label() const { return i%13!=4; }
    bool Edit() const { return i%9!=2; }
    bool Marked() const { return i%3!=1; }
    const char* Initial() const { return i&1?"Previous message":""; }
    const char* Existing() const { return i&2?"Log":""; }
    const char* Name() const {
        const char* names[]{"","Alex",u8"Élodie","Name longer than fifteen",u8"小林"};
        return names[i/4%5];
    }
    const char* Text() const {
        const char* values[]{"","Hi",u8"¿Qué tal?","A longer line in the input","100% %s","abc\ndef"};
        return values[i/2%6];
    }
    std::string Message(U j) const {
        switch ((i+j)%7) {
        case 0:return {};
        case 1:return "x";
        case 2:return u8"réponse";
        case 3:return "Large payload body from fixture";
        case 4:return "line\nnewline";
        case 5:return std::string("abc\0tail",8);
        default:return "100% %s";
        }
    }
};
inline void Put(const std::string& text) {
    std::putchar('[');
    for (unsigned char c:text) {
        if (!c) std::printf("<zero>");
        else if (c=='\n') std::printf("<nl>");
        else std::putchar(c);
    }
    std::putchar(']');
}
inline void Sent(U channel,const char* text) { std::printf(" send%u",channel);Put(text?text:"(null)"); }
inline void Scroll(const std::string& text) { std::printf(" scroll");Put(text); }
inline void Snapshot(const std::string& log,const std::string& label,const std::string& edit,U cursor,U first,U count) {
    std::printf(" box%u.%u.%u",cursor,first,count);
    Put(log);Put(label);Put(edit);
}
template<class Test> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Test test;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        test.Step(Trial{i});
        std::putchar('\n');
    }
    return 0;
}
} // namespace scgamechat
