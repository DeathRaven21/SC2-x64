#pragma once
#include "maui_host.h"
#include "float_fixture.h"

namespace treewheel {
using namespace mauitest;
inline std::string Name(U id) {
    return std::to_string(1000+id)+(id%3==0?" longer string outside the inline buffer":"");
}
inline constexpr char setup[]=R"(
control=moho.control_methods
widget=moho.treewheel_methods
function expect(v) emit(v and "1" or "0") end
expect(widget[1]==control)
expect(not pcall(InternalCreateTreeWheel,{},{}))
a={
    OnInit=function(self) emit("i") expect(self==a) end,
    OnDestroy=function(self) emit("d") end,
    HandleEvent=function(self,event) emit("e") return true end
}
expect(InternalCreateTreeWheel(a,root)==a)
expect(control.GetParent(a)==root and control.GetRootFrame(a)==root)
emit(control.GetName(a))
)";
template<class Host> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    floats::Random r{0x9af1f0};
    for (U i=0;i<count;++i) {
        Host h;
        std::printf("%u ",i);
        h.Run(setup);
        h.Start();
        char script[256];
        std::snprintf(script,sizeof(script),
            "box(a,%d,%d,%d,%d,%d) control.SetName(a,'%s') emit(control.GetName(a))",
            int(i%41)-20,int(i%27)-12,int(i%131),int(i%97),int(i%47),Name(i).c_str());
        h.Run(script);
        h.Slots(i);
        h.Populate(i%5);
        U n=(1u<<(1+i%5))-1;
        h.Initialize(n);
        while (n) {
            U first=r.Next()%n;
            U last=first+1+r.Next()%(n-first);
            h.Erase(first,last);
            n-=last-first;
        }
        h.Erase(0,0);
        h.End();
        std::printf(" %s\n",h.Result().c_str());
    }
    return 0;
}
} // namespace treewheel
