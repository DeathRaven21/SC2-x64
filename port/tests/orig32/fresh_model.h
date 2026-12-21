#pragma once
#include "fresh_script.h"
#include "scm_resource.h"

namespace freshscript {
// Feed the original SCM factory an in-memory file, keeping the session's
// terrain and script file providers intact.
struct Model {
    scm32::Resource mesh;
    explicit Model(const std::string& path) {
        U previous=Word(0x18ca488);
        ani32::vfsSlots[4]=P(reinterpret_cast<void*>(ani32::ToVirtual));
        ani32::disk[22]=P(&ani32::vfs);
        Word(0x18ca488)=P(ani32::disk);
        anires::input=&scmtest::file;
        HookJump(0x475220,reinterpret_cast<void*>(ani32::ReadView));
        Verify(mesh.Load(path));
        Word(0x18ca488)=previous;
    }
    Model(U unit,const std::string& path) : Model(path) {
        Install(unit+8);
        reftest::Text missing;
        missing.assign("missing",7);
        Call(0x79f1c0,{0,unit+8},{P(&missing),0,1,1});
    }
    Model(const Model&)=delete;
    Model& operator=(const Model&)=delete;
    ~Model() { mesh.Drop(); }
    void Install(U e) {
        Verify(!Word(e+0x70) && !Word(e+0x74));
        Word(e+0x70)=mesh.mesh;Word(e+0x74)=P(mesh.handle.control);
        ++mesh.handle.control->strong;
    }
};
} // namespace freshscript
