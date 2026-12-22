#include "ref_view.h"
#include "../hudcaps_fixture.h"

namespace hudcaps {
struct Original {
    static U Cap(const std::string& name) {
        reftest::Text s;
        s.assign(name.data(),name.size());
        return Call(0xbcc8e0,{0,0,0,0,P(&s)});
    }
    static std::vector<std::string> Names(U bits) {
        U v[4]{};
        if (Call(0xbcbfa0,{},{P(v),bits})!=P(v)) std::abort();
        std::vector<std::string> names;
        for (U p=v[1];p!=v[2];p+=28) {
            auto& s=*reinterpret_cast<reftest::Text*>(p);
            names.emplace_back(reftest::Data(s),s.size);
        }
        Call(0x40f410,{0,0,0,0,P(v)});
        return names;
    }
};
} // namespace hudcaps

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return hudcaps::Compare<hudcaps::Original>(argc,argv);
}
