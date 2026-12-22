#include "CameraImpl.h"

namespace Moho {
namespace {
struct CameraImplTypeInfo final : gpg::RType {
    CameraImplTypeInfo() {
        gpg::RTYPE_Register(&typeid(CameraImpl),this,".?AVCameraImpl@Moho@@");
    }
    const char* GetName() const override { return "CameraImpl"; }               // 0x9c1600
    void Init() override {                                                     // 0x9c15e0
        mSize=sizeof(CameraImpl);
        // The x86 CScriptEvent base starts at +0xc. Its CScriptObject
        // holds the Lua reference. Both offsets change on a 64-bit host.
        CameraImpl sample(1,1);
        auto event=reinterpret_cast<std::uintptr_t>(static_cast<CScriptEvent*>(&sample));
        auto offset=event-reinterpret_cast<std::uintptr_t>(&sample);
        auto* type=gpg::RTYPE_Of<CScriptEvent>();
        AddBase({type->GetName(),type,int(offset)});                            // 0x9c8890
        Finish();
    }
};
} // namespace

void CameraImpl::RegisterReflection() {
    CScriptEvent::RegisterReflection();
    static CameraImplTypeInfo type;
}
gpg::RType* CameraImpl::GetClass() const { return gpg::RTYPE_Of<CameraImpl>(); }
gpg::RRef CameraImpl::GetDerivedObjectRef() { return {this,GetClass()}; }
} // namespace Moho
