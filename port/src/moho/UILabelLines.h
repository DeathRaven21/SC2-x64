#pragma once
#include <functional>
#include <string>
#include <vector>

namespace Moho::ui {
struct LabelLines {
    std::vector<std::string> lines;

    int Width(const std::function<float(const char*)>& measure) const {         // 0xb1b6c0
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