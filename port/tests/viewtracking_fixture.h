#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char trackScript[]=R"(
function import(path)
  assert(path=='/lua/ui/game/tracking.lua')
  return {OnTrackUnit=function(name,flag,...)
    assert(type(name)=='string' and type(flag)=='boolean' and select('#',...)==0)
    result=result..'/'..name..(flag and '+' or '-')
  end}
end
)";
inline const char* CameraName(U index) {
    const char* names[]{"WorldCamera","","123456789abcdef","123456789abcdefg",
                         "An alternate primary world view"};
    return names[index%5];
}
inline void Status(int active,bool root,bool child,bool leaf) {
    std::printf(" [%d:%d%d%d]",active,int(root),int(child),int(leaf));
}
template<class Host> int TrackingCases(int argc,char** argv) {
    Host host;
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        host.Begin(i);
        host.Attach(0);
        host.Attach(0);
        host.Notify(0,CameraName(i),true);
        host.Show();
        host.Attach(1);
        host.Notify(0,"old",false);
        host.Show();
        host.Notify(1,CameraName(i+2),i&2);
        host.Show();
        host.Stop(1);
        host.Show();
        host.Detach(i%5);
        host.Notify(1,"detached",true);
        host.Show();
        host.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace mauitest
