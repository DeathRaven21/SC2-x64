#include "classic_locale.h"
#include "gameapplicationstats.h"

namespace appstats {
struct Original {
    static std::string Size(int bytes) {
        stats32::Text result{};
        Check(Call(0xc9dbd0,{},{P(&result),U(bytes)})==P(&result));
        return stats32::Take(result);
    }
    void Update(const std::vector<Region>& input) {
        Select(input);
        Call(0xc9dcd0);
        Check(offset==0x80000000u && cursor+1==snapshot.size());
    }
    void Dump(U index) { appstats::Dump(index); }
};
} // namespace appstats
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    appstats::Prepare();
    return appstats::Run<appstats::Original>(argc,argv);
}
