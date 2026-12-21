#include "../src/moho/UnitSubmission.h"
#include "unitpasses_fixture.h"
#include <vector>

namespace unitpasses {
using namespace Moho::draw;
struct Test {
    const Case* sample=nullptr;
    struct Group { U id; UnitGroupFlags flags; };
    void Begin(bool depth) {
        unitpasses::Begin(sample->vp);
        if (!depth) Print(2u);
    }
    void Colors(Group& item) {
        const auto& g=sample->entries[item.id];
        Color(UnitTeamColor(g.color1));
        Color(UnitTeamColor(g.color2));
    }
    void Clip(bool active) { unitpasses::Clip(active); }
    bool Submit(Group& item,bool depth) {
        const auto& g=sample->entries[item.id];
        auto set=UnitMaterialSet(g.set,g.setCount,depth);
        unitpasses::Submit(item.id,unsigned(set),depth?0:g.lights,g.animated);
        return true;
    }
    void Draw(const Case& c) {
        sample=&c;
        Group groups[10]{};
        std::vector<Group*> order;
        for (U i=0;i<c.count;++i) {
            auto& g=c.entries[i];
            groups[i].id=i;
            groups[i].flags.Set(g.blueprint,g.after,g.clip,g.belowAbove);
            order.push_back(groups+i);
        }
        UnitSubmission pass{c.depth,c.clip,c.layers,c.mask};
        if (!pass.Draw(order,*this)) std::abort();
    }
};
}
int main(int argc,char** argv) {
    return unitpasses::Run<unitpasses::Test>(argc>1?std::atoi(argv[1]):4096);
}
