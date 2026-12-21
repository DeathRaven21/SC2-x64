#include "float_fixture.h"
#include <cctype>
#include <string>

namespace scriptcolor {
inline int Run(unsigned count) {
    auto names=Start();
    std::printf("%s\n",names.c_str());
    unsigned total=0;
    for (std::size_t start=0;start<names.size();) {
        auto end=names.find(',',start);
        auto name=names.substr(start,end-start);
        Probe(name,0x12345678);
        for (std::size_t j=0;j<name.size();++j)
            name[j]=char(j&1?std::toupper(name[j]):std::tolower(name[j]));
        Probe(name,0xffffffff);
        ++total;
        if (end==std::string::npos) break;
        start=end+1;
    }
    if (total!=141) return 3;
    for (auto* s:{"","0","12q3cd","12345678","ffffffff","aAbBcC","WhiteSmoke",
                  " Yellow","0x556677","#000000","FFFFG000","000000","transparent"})
        Probe(s,0xcdcdcdcd);
    floats::Random rng{0x4e7160};
    for (unsigned i=0;i<count;++i) {
        static constexpr char digits[]="0123456789aAbBcCdDeEfF";
        std::string s(i%3==0?6:i%3==1?8:rng.Next()%22,0);
        for (auto& c:s) c=digits[rng.Next()%(sizeof(digits)-1)];
        if (i%3 && !s.empty()) s[rng.Next()%s.size()]='g';
        Probe(s,rng.Next());
    }
    Finish();
    return 0;
}
} // namespace scriptcolor
