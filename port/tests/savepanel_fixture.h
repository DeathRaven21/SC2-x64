#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace savepanel {
using U=std::uint32_t;
struct Case {
    int first,top,height,count,selection;
    float advance,leading;
    bool load;
    unsigned button;
    std::vector<std::string> names;
    explicit Case(unsigned seed) {
        auto next=[&](int n) {seed=1664525u*seed+1013904223u;return int((seed>>8)%unsigned(n));};
        count=next(31);
        first=next(count+1);
        top=next(801)-400;
        height=next(451)+10;
        selection=next(count+1)-1;
        advance=float(next(19)+11)+.25f*next(4);
        leading=float(next(5));
        load=next(2)!=0;
        button=next(3)?1u:unsigned(next(5));
        for (int j=0;j<count;++j)
            names.push_back("Save_"+std::to_string(j)+"-"+std::to_string(next(100000)));
    }
};

template<class Driver> int Run(int count) {
    for (int i=0;i<count;++i) {
        Case test(i);
        Driver picker(test);
        std::printf("%d ",i);
        picker.Open();
        float pitch=test.advance+test.leading;
        for (float at:{0.f,.5f,pitch-.125f,pitch,2*pitch,3*pitch+.5f,
                       float(test.height)-.125f,float(test.height)})
            std::printf("%d ",picker.Row(test.top+at));
        picker.Select(test.selection);
        picker.Confirm(test.button);
        picker.Cancel(test.button);
        std::puts("");
    }
    return 0;
}
} // namespace savepanel
