#pragma once
#include "MauiControl.h"
#include <memory>

namespace Moho {
class CJoyEventMapper;
class MauiFrameInput;
class CMauiFrame final : public CMauiControl, public std::enable_shared_from_this<CMauiFrame> {
public:
    explicit CMauiFrame(const LuaObject& table);                                // 0x999a30
    ~CMauiFrame() override;                                                     // 0x999b80
    static void RegisterReflection();
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;

    void SetSize(int width,int height);                                         // 0x999cc0
    void OnFrame(float seconds) override;                                      // 0x999d20
    float GetTopmostDepth() const;                                             // 0x999e00
    int GetTargetHead() const { return mTargetHead; }
    void SetTargetHead(int n) { mTargetHead=n; }
    void Dump() override;                                                      // 0x999ea0
    void DumpTree();                                                           // 0x999e70
    void DumpAt(float x,float y);                                              // 0x999ec0
    void CapturePointer(bool) override;
    MauiFrameInput& Input() { return *mInput; }
    void Collect();                                                            // 0x999c80
private:
    std::unique_ptr<MauiFrameInput> mInput;                                     // +0x140
    std::unique_ptr<CJoyEventMapper> mMapper;                                   // +0x144
    int mTargetHead=0;                                                          // +0x148
};

void MAUI_RegisterFrameMethods(lua_State*);
std::shared_ptr<CMauiFrame> MAUI_CreateFrame(lua_State*);                        // 0x9997e0
} // namespace Moho
