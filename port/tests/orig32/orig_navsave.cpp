#include "navschedule_driver.h"
#include "console.h"
#include "../navsave_fixture.h"

namespace navsave {
static constexpr U command=0x18e3d38;
static U Find() {
    console32::TempText name("gpnav_Save");
    return Call(0x861f70,{},{P(&name)});
}

struct Original : OriginalManager {
    using OriginalManager::OriginalManager;
    bool Active(U id) { return Call(0xb4f910,{0,0,0,0,manager+0x5c},{id})&255; }
    void Save(const Arguments& input) {
        U sim[0x930/4]{};
        sim[0x92c/4]=P(&manager);
        console32::TempArgs args;
        for (auto& s:input) args.Push(s.c_str());
        Call(0x861f20,{0,command},{P(sim),P(&args),0,0,0});
    }
};
} // namespace navsave

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    console32::SetupCommands();
    SetImport(0x10c5368,reinterpret_cast<void*>(SetFilePointerEx));
    SetImport(0x10c5558,reinterpret_cast<void*>(CreateFileW));
    SetImport(0x10c5514,reinterpret_cast<void*>(WriteFile));
    SetImport(0x10c5550,reinterpret_cast<void*>(ReadFile));
    SetImport(0x10c55bc,reinterpret_cast<void*>(CloseHandle));
    navwave::Setup();
    HookJump(0xf21edc,reinterpret_cast<void*>(navschedule::Format));
    Call(0x107eb50);
    navsave::Require(navsave::Find()==navsave::command && !nav32::Byte(navsave::command+8));
    int result=navsave::Run<navsave::Original>(argc,argv);
    Call(0x10b0f50);
    navsave::Require(!navsave::Find());
    SetImport(0x10c55bc,reinterpret_cast<void*>(console32::Close));
    console32::FinishCommands();
    return result;
}
