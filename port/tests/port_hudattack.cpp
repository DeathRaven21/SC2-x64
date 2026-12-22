#include "../src/moho/HudCommandControls.h"
#include "hudattack_fixture.h"

namespace hudattack {
struct Player {
    Moho::ui::Element attack;
    bool active=false;
    void Select(const Frame& f) {
        active=f.wasActive;
        for (U j=0;j<4;++j) attack.style.textures[j]="untouched";
        Moho::ui::HudCommandControls::AttackIcon icon;
        for (U i=0;i<f.count;++i) icon.Include(f.Launcher(i),f.Other(i));
        icon.Update(f.present?&attack:nullptr,active,bitmap);
    }
    bool Active() const { return active; }
    const std::string& Path(U j) const {
        // Original button fields store down before over. The scene style
        // uses the order in the packed control instead.
        static constexpr U slots[]={0,2,1,3};
        return attack.style.textures[slots[j]];
    }
};
} // namespace hudattack
int main(int argc,char** argv) {
    return hudattack::Run<hudattack::Player>(argc>1?std::atoi(argv[1]):2560);
}
