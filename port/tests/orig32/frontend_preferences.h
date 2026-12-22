#pragma once
#include "blueprint.h"

namespace frontend32 {
// The data VM is local to the fixture. No path is opened.
struct Preferences {
    using U=unsigned;
    U prefs[29]{},base=P(prefs);
    Preferences() {
        if (Call(0xac7f90,{},{base})!=base) std::abort();
        Activate(true);
    }
    Preferences(const Preferences&)=delete;
    Preferences& operator=(const Preferences&)=delete;
    ~Preferences() {
        Activate(false);
        Call(0xac8020,{0,base});
    }
    void Activate(bool active) { bvser32::Word(0x18f1c90)=active?base:0; }
    void SetProfile(const std::string& profile) {
        if (script32::Run(prefs[22],("input="+profile).c_str(),"@profile")) std::abort();
        U ref[5]{};
        blueprint32::Get(base+60,ref,"input");
        reftest::Text key;
        key.assign("profile",7);
        Call(0xac8c50,{0,base},{P(&key),P(ref)});
        blueprint32::Release(ref);
    }
};
} // namespace frontend32
