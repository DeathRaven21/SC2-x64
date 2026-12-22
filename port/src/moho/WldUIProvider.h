#pragma once
#include "LuaBinder.h"
#include "PrefetchSet.h"
#include "ScriptObject.h"
#include <memory>
#include <string>

namespace Moho {

class IWldUIProvider {
public:
    virtual ~IWldUIProvider()=default;                                        // 0xa69050
    virtual void StartLoadingDialog(const std::string&)=0;
    virtual void UpdateLoadingDialog(float)=0;
    virtual bool StopLoadingDialog()=0;
    virtual void StartWaitingDialog()=0;
    virtual void UpdateWaitingDialog(float)=0;
    virtual void StopWaitingDialog()=0;
    virtual void PrefetchTextures()=0;
    virtual bool TexturesReady() const=0;
    virtual void CreateGameInterface(bool)=0;
    virtual void OnStart()=0;
    virtual void DestroyGameInterface()=0;
    virtual void CreateNewUI()=0;
    virtual void PostNewUIInit()=0;
};

class CLuaWldUIProvider final : public IWldUIProvider, public CScriptObject {
    ResourceFactoryHost* resources;
    CPrefetchSet pending;
public:
    explicit CLuaWldUIProvider(const LuaObject&,ResourceFactoryHost* resources=nullptr); // 0xa69220
    ~CLuaWldUIProvider() override=default;
    static void RegisterReflection();
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;
    void StartLoadingDialog(const std::string&) override;                     // 0xa69340
    void UpdateLoadingDialog(float) override;                                 // 0xa693a0
    bool StopLoadingDialog() override;                                        // 0xa693c0
    void StartWaitingDialog() override;                                       // 0xa69480
    void UpdateWaitingDialog(float) override;                                 // 0xa69490
    void StopWaitingDialog() override;                                        // 0xa694b0
    void PrefetchTextures() override;                                         // 0xa694d0
    bool TexturesReady() const override;                                      // 0xa69730
    void CreateGameInterface(bool) override;                                  // 0xa697a0
    void OnStart() override;                                                  // 0xa694c0
    void DestroyGameInterface() override;                                     // 0xa697e0
    void CreateNewUI() override;                                              // 0xa697c0
    void PostNewUIInit() override;                                            // 0xa697d0
    const CPrefetchSet::Handles& Requests() const { return pending.mHandles; }
};

// Own the active provider for one user VM. Reset before closing its Lua state.
// Registration forms outlive all closures that borrow the binding context.
class WldUIBindings {
    ResourceFactoryHost* resources;
    CScrLuaClassBinder methods;
    CScrLuaBinder create,destroy;
    std::unique_ptr<CLuaWldUIProvider> current;                                // 0x18ca62c
    static int Create(lua_State*);
    static int Destroy(lua_State*);
public:
    explicit WldUIBindings(LuaInitGroups&,ResourceFactoryHost* resources=nullptr);
    IWldUIProvider* Current() const { return current.get(); }
    void Reset() { current.reset(); }
};
} // namespace Moho
