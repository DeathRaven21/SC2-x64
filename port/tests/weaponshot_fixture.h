#pragma once
#include "projlaunch_fixture.h"
#include <string>

namespace projlaunch {
const char initWeapon[]=R"(
for _,mt in pairs(__factory_objects) do
    if type(mt)=='table' and mt.FireWeapon and mt.CreateProjectile then
        weapon=setmetatable({},mt)
        break
    end
end
assert(weapon)
function launch(self)
    note('begin')
    local function capture(...)
        note('n='..select('#',...))
        shot=...
        if shot then
            assert(type(shot)=='table' and shot._c_object~=nil)
            function shot:OnImpact(kind,other)
                assert(self==shot and other==nil)
                self.impact=kind
                note('impact/'..kind)
            end
            function shot:OnDestroy() note('destroy') end
            note('created')
        end
    end
    capture(self:CreateProjectile(bone))
    note('end')
end
weapon.OnFire=launch
)";
inline std::string PrepareShot(U i) {
    const char* bones[]{"nil","-1","-2","0","3.75","-3.25","'nosuchbone'","'-2'","'-1'","'1'","false"};
    return std::string("result='' shot=nil bone=")+bones[i%11];
}
inline bool Manual(U i) { return i%4==0; }
inline bool Trigger(U i) { return i%4==1; }
inline bool Scheduled(U i) { return i%4==3; }
inline Sample ConfigureShot(Sample v) {
    if (Scheduled(v.index)) {
        // Let the task stage carry scheduled shots through expiry and the
        // following tick. Terrain and entity hits have separate sweep cases.
        v.attrs[4]=.1f;
        v.attrs[5]=0;
        v.flags[3]=v.flags[4]=false;
    }
    return v;
}
inline bool Enabled(U i) { return i%7!=0; }
inline bool Blocked(U i) { return i%9==5; }
inline bool Expected(U i) { return Enabled(i) && (Manual(i) || !Blocked(i)); }
} // namespace projlaunch