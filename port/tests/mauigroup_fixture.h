#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char groupScript[]=R"(
local c=moho.control_methods
assert(moho.group_methods[1]==c)
groups={}
for j=1,1+math.mod(index,9) do
    local parent=groups[math.floor(j/2)] or view
    local t={}
    groups[j]=t
    function t:OnInit() emit('i'..j..':'..c.GetName(self)) end
    function t:OnDestroy() emit('d'..j) end
    function t:OnFrame(dt) emit('f'..j..':'..dt) end
    assert(InternalCreateGroup(t,parent)==t)
    assert(c.GetParent(t)==parent and c.GetRootFrame(t)==view)
    emit('r'..c.GetRenderPass(t)..':'..tostring(c.IsHidden(t)))
    c.SetRenderPass(t,index+j)
    if math.mod(index+j,5)==0 then c.Hide(t) end
    c.SetNeedsFrameUpdate(t,math.mod(j,2)==1)
    box(t,10*j,9*j,index+7,index+17,j)
end
)";
template<class Host> int GroupCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Host host;
        host.Run(frameSetup);
        host.Open(1);
        char init[64];
        std::snprintf(init,sizeof init,"manual={} index=%u",i);
        host.Run(init);
        host.Direct();
        host.Run(groupScript);
        host.Verify();
        host.Update(.125f);
        if (i%3==1) host.Run("moho.control_methods.Destroy(groups[1])");
        host.Update(.25f);
        host.End();
        std::printf("%u %s\n",i,host.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
