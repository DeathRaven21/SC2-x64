#pragma once
#include "CommandTask.h"
#include "CUnitCommand.h"
#include "LuaBinder.h"

namespace Moho {
class CUnitScriptTask final : public CCommandTask,public CScriptObject,public Listener<ECommandEvent> {
public:
    CUnitScriptTask()=default;
    CUnitScriptTask(CCommandTask&,const LuaObject&);                          // 0x6f74b0
    ~CUnitScriptTask() override;                                             // 0x6f7de0
    gpg::RType* GetClass() const override;                                     // 0x6f73c0
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x6f73e0
    int Execute() override;                                                   // 0x6f7ce0
    void OnEvent(ECommandEvent) override;                                     // 0x6f7d90
    void SetAIResult(EAiResult value) { if (mResultOut) *mResultOut=value; } // 0x6f7a10

    CUnitCommand* mCommand=nullptr;                                           // +0x70
    LuaObject mData;                                                         // +0x74
    LuaObject mUnknown88;                                                    // +0x88
    std::string mPath;                                                        // +0x9c
private:
    LuaObject ImportClass();                                                  // 0x6f7690
};

LuaMetatableFactory& ScriptTaskMethods();                                    // 0x1577d2c
class ScriptTaskLuaBindings {
public:
    explicit ScriptTaskLuaBindings(LuaInitGroups&);
private:
    CScrLuaClassBinder mClass;
    CScrLuaBinder mGetUnit,mSetAIResult,mMove,mMoveNear;
};
void COMMAND_RegisterScriptTask();
} // namespace Moho
