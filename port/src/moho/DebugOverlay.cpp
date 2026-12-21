#include "DebugOverlay.h"
#include "BlueprintType.h"

namespace Moho {

gpg::DListNode& RDebugOverlayClass::Registry() {
    struct Head : gpg::DListNode {
        ~Head() { Unlink(); }
    };
    static Head head;
    return head;
}

RDebugOverlayClass::RDebugOverlayClass(const std::type_info& info,const char* name,
        const char* descriptor,int size,const char* label,const char* help,Defaults defaults)
    : mName(name),mObjectSize(size),mInitialLabel(label),mInitialHelp(help),mDefaults(defaults) {
    gpg::RTYPE_Register(&info,this,descriptor);
}

RDebugOverlayClass::~RDebugOverlayClass() { Unlink(); }

gpg::RType* RDebugOverlayClass::GetClass() const {
    return gpg::RTYPE_Of<RDebugOverlayClass>();
}

void RDebugOverlayClass::Register(const char* label,const char* help) {
    mLabel=label;
    mHelp=help;
    MoveToTailOf(&Registry());
}

void RDebugOverlayClass::Init() {
    mSize=mObjectSize;
    if (mDefaults) mDefaults(*this);
    auto* base=mDefaults ? gpg::RTYPE_Of<RDebugOverlay>() : gpg::RTYPE_Of<gpg::RObject>();
    AddBase({base->GetName(),base,0});                                         // 0x733850, 0x734590
    if (mDefaults) Register(mInitialLabel,mInitialHelp);
    Finish();
}

void RegisterDebugOverlayBase() {
    static BlueprintType<RDebugOverlayClass> meta("RDebugOverlayClass",".?AVRDebugOverlayClass@Moho@@",
        [](auto& t) { t.template Base<gpg::RType>(); });                      // 0x733630, 0x734530
    static RDebugOverlayClass base(typeid(RDebugOverlay),"RDebugOverlay",".?AVRDebugOverlay@Moho@@",
        sizeof(RDebugOverlay),nullptr,nullptr,nullptr);                      // 0x733870
}
} // namespace Moho
