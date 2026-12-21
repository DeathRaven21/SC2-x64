#pragma once
#include "statvalues.h"
#include "classic_locale.h"

namespace scr {
using U=uint32_t;
using Text=stats32::Text;
inline std::string Read(const Text& t) { return std::string(t.c_str(),t.size); }
struct Temp : Text {
    explicit Temp(const std::string& s) : Text{} {
        capacity=15;
        Call(0x405770,{0,P(this)},{P(s.data()),U(s.size())});
    }
    ~Temp() { Call(0x4034a0,{0,P(this)}); }
};
inline void Print(const std::string&);
struct Frame {
    U vt;
    Text source,name;
    int line;
    Frame(const std::string& path,const std::string& fn,int value) {
        Temp a(path),b(fn);
        if (Call(0x4e47d0,{},{P(this),P(&a),P(&b),U(value)})!=P(this) || vt!=0x1346a50)
            std::abort();
    }
    ~Frame() { Call(0x4e47b0,{0,P(this)},{0}); }
    void Show() const {
        Print(Read(source));
        Print(Read(name));
        floats::Print(line);
    }
};
struct Point {
    U vt;
    bool enabled;
    Text source;
    int line;
    explicit Point(const std::string& raw) {
        Temp t(raw);
        if (Call(0x4e4900,{},{P(this),P(&t)})!=P(this) || vt!=0x1346a6c) std::abort();
    }
    Point(const std::string& path,int value) {
        Temp t(path);
        if (Call(0x4e4960,{0,0,0,0,P(this)},{P(&t),U(value)})!=P(this) || vt!=0x1346a6c) std::abort();
    }
    ~Point() {
        if (enabled) Call(0x4e49a0,{0,P(this)});
        else Call(0x4e48c0,{0,P(this)},{0});
    }
    void Parse(const std::string& input) {
        Temp t(input);
        Call(0x4e49d0,{},{P(this),P(&t)});
    }
    std::string Format() const {
        Text text{};
        if (Call(0x4e4b70,{0,P(this)},{P(&text)})!=P(&text)) std::abort();
        return stats32::Take(text);
    }
    void Show() const {
        floats::Print(unsigned(enabled));
        floats::Print(line);
        Print(Read(source));
        Print(Format());
    }
};
static_assert(sizeof(Frame)==64 && sizeof(Point)==40);
} // namespace scr
