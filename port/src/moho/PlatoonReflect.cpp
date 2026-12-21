#include "Platoon.h"

namespace Moho {
namespace {
struct CSquadTypeInfo final : gpg::RType {
    CSquadTypeInfo() {
        gpg::RTYPE_Register(&typeid(CSquad),this,".?AVCSquad@Moho@@");       // 0x83fd40
    }
    void Init() override { mSize=sizeof(CSquad); Finish(); }                  // 0x83fda0
    const char* GetName() const override { return "CSquad"; }
};

struct CPlatoonTypeInfo final : gpg::RType {
    CPlatoonTypeInfo() {
        gpg::RTYPE_Register(&typeid(CPlatoon),this,".?AVCPlatoon@Moho@@");    // 0x840d00
    }
    void Init() override {
        mSize=sizeof(CPlatoon);
        auto* base=gpg::RTYPE_Of<CScriptObject>();                            // 0x84a0e0
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "CPlatoon"; }
};
} // namespace

void CPlatoon::RegisterReflection() {
    CScriptObject::RegisterReflection();
    static CSquadTypeInfo squad;
    static CPlatoonTypeInfo platoon;
}
gpg::RType* CPlatoon::GetClass() const { return gpg::RTYPE_Of<CPlatoon>(); }
gpg::RRef CPlatoon::GetDerivedObjectRef() { return {this,GetClass()}; }
} // namespace Moho
