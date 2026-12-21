#pragma once
#include "SimBeat.h"
#include "gpg/RType.h"
#include <new>
#include <string>

namespace Moho {

// In the original the +0xc listener callback follows the three RObject slots.
// The native beat driver has a separate listener interface for this callback.
class RDebugOverlay : public gpg::RObject,public SimBeatListener {
public:
    RDebugOverlay()=default;
    RDebugOverlay(const RDebugOverlay&)=delete;
    RDebugOverlay& operator=(const RDebugOverlay&)=delete;
    ~RDebugOverlay() override=default;                                         // 0x72c100, 0x732520
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    void BeatComplete(Sim& sim) final { Draw(sim); }
    virtual void Draw(Sim&) {}                                                // 0x7338d0
};

// Overlay descriptors form a second ring. Its order is the order of first
// type lookups, independent of the active listeners in each simulation.
class RDebugOverlayClass final : public gpg::RType,public gpg::DListNode {
public:
    using Defaults=void (*)(gpg::RType&);
    RDebugOverlayClass(const std::type_info&,const char* name,const char* descriptor,
                       int size,const char* label,const char* help,Defaults);
    ~RDebugOverlayClass() override;                                           // 0x72c320, 0x72c3e0
    gpg::RType* GetClass() const override;                                    // 0x72c090
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }    // 0x72c0b0
    const char* GetName() const override { return mName; }
    void Init() override;
    void Register(const char* label,const char* help);                         // 0x733710
    const char* Label() const { return mLabel.c_str(); }                     // 0x733520
    const char* Help() const { return mHelp.c_str(); }                       // 0x733540
    static gpg::DListNode& Registry();                                        // 0x733560
private:
    std::string mLabel,mHelp;
    const char* mName;
    int mObjectSize;
    const char* mInitialLabel;
    const char* mInitialHelp;
    Defaults mDefaults;
};

void RegisterDebugOverlayBase();                                              // 0x7335d0, 0x7337c0

template<class T>
void RegisterDebugOverlay(const char* name,const char* descriptor,const char* label,const char* help) {
    RegisterDebugOverlayBase();
    static RDebugOverlayClass type(typeid(T),name,descriptor,sizeof(T),label,help,
        [](gpg::RType& t) {
            using Ref=gpg::RRef;
            t.mFuncs[0]=reinterpret_cast<void*>(+[](Ref* out) {
                *out=gpg::REF_MakeDynamic(new T);
                return out;
            });
            t.mFuncs[2]=reinterpret_cast<void*>(+[](void* p) { delete static_cast<T*>(p); });
            t.mFuncs[3]=reinterpret_cast<void*>(+[](Ref* out,void* p) {
                *out=gpg::REF_MakeDynamic(p ? new(p) T : nullptr);
                return out;
            });
            t.mFuncs[5]=reinterpret_cast<void*>(+[](void* p) { static_cast<T*>(p)->~T(); });
        });
}
} // namespace Moho
