#pragma once
#include "research_db.h"
#include "../src/moho/KoreReflection.h"
#include "../src/moho/ResearchArchive.h"
#include "../src/moho/SimArmyReflect.h"
#include "../src/moho/SimReflect.h"

namespace research64 {
struct Root {
    ScriptState vm;
    Sim sim;
    Army army;
    Root() {
        sim.mLua=vm.Get();
        army.sim=&sim;
    }
    static void RegisterRoot() {
        RESEARCH_RegisterArchive();
        gpg::SER_RunHelpers();
        gpg::RTYPE_Register(&typeid(Army),gpg::RTYPE_Of<SimArmy>());
    }
    void Bind(gpg::BinaryWriteArchive& a) {
        a.PreRegisterOwned(gpg::REF_MakeDynamic(&sim));
        a.PreRegisterOwned(gpg::REF_MakeDynamic<SimArmy>(&army));
    }
    void Bind(gpg::BinaryReadArchive& a) {
        a.PreRegister(gpg::REF_MakeDynamic(&sim));
        a.PreRegister(gpg::REF_MakeDynamic<SimArmy>(&army));
    }
};
} // namespace research64
