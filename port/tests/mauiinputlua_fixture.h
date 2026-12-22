#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char inputScript[]=R"(
local function note(value) emit(tostring(value)) emit('|') end
assert(InternalCreateText(item,root)==item)
note(GetBuildVersion())
note(IsBuildQueueInAppendMode())
for _,x in {false,true,0,1,'',{},'abc'} do
    note(LogicalXOR(x,false))
    note(LogicalXOR(x,true))
end
note(LogicalXOR(nil,true))
note(LogicalXOR())
assert(DisableMouse()==nil)
assert(not AnyInputCapture() and GetInputCapture()==nil)
assert(AddInputCapture(root)==nil)
assert(GetInputCapture()==root)
AddInputCapture(item)
AddInputCapture(root)
assert(RemoveInputCapture(root)==nil)
assert(GetInputCapture()==item)
RemoveInputCapture(item)
RemoveInputCapture(item)
assert(AnyInputCapture() and GetInputCapture()==root)
RemoveInputCapture(root)
assert(GetInputCapture()==nil)
if math.mod(index,2)==0 then AddInputCapture(item) end
local s=string.rep('Abc',math.mod(index,19))..tostring(index)
if math.mod(index,7)==0 then s='' end
if math.mod(index,9)==0 then s=index end
hash=HashString(s)
note(type(hash))
assert(HashString(tostring(s)..'\000after')==hash)
note(AnyInputCapture())
)";

inline constexpr char afterInput[]=R"(
emit(tostring(AnyInputCapture()))
assert(GetInputCapture()==nil and not AnyInputCapture())
assert(EnableMouse()==nil)
)";
template<class Host> int InputLuaCases(int argc,char** argv) {
    unsigned n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Host host;
        host.Append(i%3==1);
        char init[96];
        std::snprintf(init,sizeof init,"root={} item={} index=%u",i);
        host.Run(init);
        host.Build();
        host.Run(inputScript);
        Check(host.Disabled());
        U hash=host.Tag();
        host.CloseControls();
        host.Run(afterInput);
        Check(!host.Disabled());
        std::printf("%u %08x %s\n",i,hash,host.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
