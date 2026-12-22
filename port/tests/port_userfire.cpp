#include "userlist_native.h"
#include "userfire_fixture.h"

namespace userlist {
struct Commands : Native {
    void Test(U i) {
        Fire f{i};
        for (U j=0;j<3;++j) {
            auto& unit=units[j];
            unit.mDead=f.Dead(j);
            auto& data=unit.mUnitVariable;
            data.mUnknown1C=int(f.Script(j));
            data.mAttributes.mCommandCaps=ERuleBPUnitCommandCaps(f.Caps(j));
            data.mAttributes.mToggleCaps=ERuleBPUnitToggleCaps(f.Toggle(j));
            data.mAttributes.mFireState=EFireState(f.State(j));
        }
        Check(!ui.Run(f.Probe().c_str(),"@args"));
        Submit(fireScript);
    }
};
} // namespace userlist
int main(int argc,char** argv) { return userlist::Run<userlist::Commands>(argc,argv); }
