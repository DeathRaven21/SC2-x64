#pragma once
#include "float_fixture.h"
#include <string>
#include <vector>

namespace overlaytest {
using U=unsigned;
using floats::Print;
inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"overlay lua %d\n",line);std::abort(); }
}

template<class Host> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):512;
    Host host;
    host.Apply(false);
    host.Script("SetOverlayFilter() SetOverlayFilters({'unknown'})");
    host.Show();
    host.Apply(true);
    floats::Random random{0xa459f0};
    for (int i=0;i<count;++i) {
        std::vector<U> ordinals;
        for (int j=0;j<i%15;++j) ordinals.push_back(random.Next()%4096);
        host.Category(ordinals);
        auto number=std::to_string(i);
        auto code=std::string("local t=")+number+R"lua(
            SetOverlayFilter('Radar',units,'08203040','Red','010203',t,2,3,4,true)
            SetOverlayFilter('Maximum',{_c_object=units},'invalid',123456,'00ff00','1.25',nil,false,t,false)
            SetOverlayFilter('A very long overlay name',units,'112233','abcdef','f0ee4567',-1,t,t/5,0,0)
            SetOverlayFilter('Z\000extra',units,nil,nil,nil,0,0,0,0,nil)
            SetOverlayFilters({'Radar','Radar','Unknown','Maximum','Z\000suffix','A very long overlay name'})
            SetOverlayFilters(32)
        )lua";
        host.Script(code.c_str());
        host.Show();
        host.Script("SetOverlayFilter('Radar',units,'ffffff','Black','80ff0088',2,3,4,5,false) "
                    "SetOverlayFilters({named='Radar'})");
        host.Show();
        host.Script("SetOverlayFilters({})");
        host.Show();
        std::puts("");
    }
    return 0;
}
} // namespace overlaytest
