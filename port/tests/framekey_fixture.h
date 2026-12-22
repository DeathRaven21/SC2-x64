#pragma once
#include "maui_host.h"

namespace mauitest {
struct KeySample {
    U i;
    int Type() const { return 9+i%3; }
    bool Focus() const { return i&1; }
    bool Scene() const { return i&2; }
    bool Capture() const { return i&4; }
    bool Expired() const { return i&8; }
    bool Disabled() const { return i%13==3; }
    bool Skipped() const { return i%23==8; }
    bool Block() const { return i%7<=3; }
    bool Consume() const { return i%5<2; }
    bool Shift() const { return i&16; }
    bool Control() const { return i&32; }
    bool Alt() const { return i&64; }
    int Key() const { return int((i*151)%419); }
    int Raw() const { return int((i*301)%521); }
};
inline constexpr char keyHandler[]=R"(
label={}
assert(InternalCreateText(label,view)==label)
function label:HandleEvent(e)
    emit('L'..e.Type..','..e.KeyCode..','..e.RawKeyCode..','..e.MouseX..','..e.MouseY)
    emit(':'..tostring(e.Control==self))
    for _,name in {'Shift','Ctrl','Alt'} do emit(e.Modifiers[name] and '1' or '0') end
    return math.mod(e.KeyCode,5)<2
end
function view:HandleEvent(e)
    emit('R'..e.Type..':'..tostring(e.Control==self))
    return false
end
)";
inline void SceneKey(U type,U x,U y,U key,U raw,U flags,U button,bool hasTarget) {
    std::printf("S%u,%x,%x,%u,%u,%u,%u,%d ",type,x,y,key,raw,flags,button,hasTarget);
}
template<class Host> int FrameKeyCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):2048;
    Host host;
    host.Run(frameSetup);
    host.Open(1);
    host.Run(keyHandler);
    for (U i=0;i<n;++i) {
        host.Run("result=''");
        bool skipped=host.Submit(KeySample{i});
        std::printf("%u %d %s\n",i,skipped,host.Result().c_str());
    }
    host.End();
    return 0;
}
} // namespace mauitest
