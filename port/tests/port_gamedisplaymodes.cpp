#include "GameDisplayModes.h"
#include "gamedisplaymodes_fixture.h"
#include <iterator>

namespace modeorder {
struct Native {
    Moho::display::ModeSet modes;
    static void Limits() {
        Moho::ui::CheckMapSize<16>(0xffffffdu);
        try { Moho::ui::CheckMapSize<16>(0xffffffeu);Check(false); }
        catch (const std::length_error&) {}
    }
    bool Insert(Mode m) { return Moho::display::AddMode(modes,m); }
    void Find(Mode m) {
        std::putchar(modes.find(m)==modes.end()?'n':'y');
        auto lower=modes.lower_bound(m);
        if (lower!=modes.end()) Print(*lower);
    }
    std::vector<Mode> Ordered() const {
        return {modes.begin(),modes.end()};
    }
    void Erase(U start,U end) {
        auto it=modes.erase(std::next(modes.begin(),start),std::next(modes.begin(),end));
        if (it!=modes.end()) Print(*it);
    }
};
} // namespace modeorder
int main(int argc,char** argv) { return modeorder::Run<modeorder::Native>(argc,argv); }
