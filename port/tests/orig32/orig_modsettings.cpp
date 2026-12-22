#include "frontend_preferences.h"
#include "../modsettings_fixture.h"

namespace modsettings {
using bvser32::Word;
static unsigned char& EnabledFlag() { return *reinterpret_cast<unsigned char*>(0x18f60e3); }
static unsigned char& DirtyFlag() { return *reinterpret_cast<unsigned char*>(0x18f70c4); }
static void __cdecl Store() { Save(EnabledFlag(),DirtyFlag()); }
struct Original : frontend32::Preferences {
    script32::State user;
    Original() {
        Word(0x18ca654)=P(user.wrapper);
        HookJump(0xacaa50,reinterpret_cast<void*>(Store));
    }
    ~Original() { Word(0x18ca654)=0; }
    void Setup(const std::string& data,bool active,bool changed) {
        const char* file=HasFile()?"fixture":"";
        Call(0x405770,{0,base+32},{P(file),U(std::strlen(file))});
        EnabledFlag()=active;
        DirtyFlag()=changed;
        blueprint32::Run(user,"__active_mods={}");
        SetProfile(data);
    }
    void MarkChanged() { Call(trial&1?0xc49e70:0xc582f0); }
    void Set(bool flag) {
        Call(0xc4c1b0,{},{flag});
        Check(!user.Top() && !Call(0x41f670,{},{prefs[22]}));
    }
    U Stored() const {
        U ref[5]{};
        reftest::Text key;
        auto path=Field();
        key.assign(path.c_str(),path.size());
        Call(0xac8e90,{0,base},{P(ref),P(&key)});
        Check(ref[1]<=1);
        U result=ref[1]?1+ref[2]:0;
        blueprint32::Release(ref);
        return result;
    }
    bool Active() const {
        U ref[5]{};
        blueprint32::Get(P(user.wrapper),ref,"__active_mods");
        bool result=ref[1]==5;
        blueprint32::Release(ref);
        return result;
    }
    bool Enabled() const { return EnabledFlag(); }
    bool Dirty() const { return DirtyFlag(); }
};
} // namespace modsettings
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return modsettings::Run<modsettings::Original>(argc,argv);
}
