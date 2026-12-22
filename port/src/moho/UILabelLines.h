#pragma once
#include <functional>
#include <string>
#include <vector>

struct lua_State;
namespace Moho::ui {
struct LabelLines {
    using Measure=std::function<float(const char*)>;
    std::vector<std::string> lines;
    std::string text;
    bool scrolling=false;
    float speed=0,elapsed=0;

    static std::vector<std::string> Words(std::string);                         // 0xb1bc30
    void Layout(int width,bool wrap,const Measure&);                           // 0xb1b780
    void SetText(const std::string&,lua_State*,bool truncate,                  // 0xb1b3d0
                 int width,bool wrap,const Measure&);
    void Update(float delta) { if (scrolling) elapsed+=delta; }               // 0xb1af30

    int Width(const Measure& measure) const {         // 0xb1b6c0
        int width=0;
        if (!measure) return width;
        for (const auto& line:lines) {
            float advance=measure(line.c_str());
            // CVTTSS2SI returns INT_MIN for a non-finite or out-of-range
            // value, which cannot increase the nonnegative maximum.
            if (advance>0 && advance<2147483648.f && int(advance)>width)
                width=int(advance);
        }
        return width;
    }
    void Remove(unsigned index) {                                              // 0xb1b720
        if (index<lines.size()) lines.erase(lines.begin()+index);
    }
};
} // namespace Moho::ui