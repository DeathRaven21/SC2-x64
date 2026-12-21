#pragma once
#include "SimConsoleState.h"
#include "ConsoleVariables.h"
#include "gpg/RType.h"
#include "gpg/Geometry.h"
#include <utility>

namespace Moho {
class Sim;
class CSimConVarBase;
class SimArmy;
struct CommandUnits;

// The last three arguments are forwarded unchanged to function commands.
struct SimCommandArgs {
    const gpg::Vector3* position=nullptr;
    SimArmy* army=nullptr;
    CommandUnits* units=nullptr;
};

class CSimConCommand {
public:
    CSimConCommand(const char* name,bool unrestricted);                        // 0x861d70
    virtual ~CSimConCommand();                                                // 0x861e90
    CSimConCommand(const CSimConCommand&)=delete;
    CSimConCommand& operator=(const CSimConCommand&)=delete;
    virtual void Execute(Sim&,const ConsoleArgs&,SimCommandArgs)=0;
    virtual CSimConVarBase* AsVariable() { return nullptr; }                  // 0x67ac70
    static CSimConCommand* Find(const std::string& name);                     // 0x861f70
    const std::string mName;
    const bool mUnrestricted;
};

class CSimConFunc final : public CSimConCommand {
public:
    using Callback=void(*)(Sim&,const ConsoleArgs&,SimCommandArgs);
    CSimConFunc(const char* name,bool unrestricted,Callback f)
        : CSimConCommand(name,unrestricted),mCallback(f) {}
    void Execute(Sim& sim,const ConsoleArgs& args,SimCommandArgs context) override {
        mCallback(sim,args,context);                                          // 0x861f20
    }
private:
    Callback mCallback;
};

class CSimConVarBase : public CSimConCommand {
public:
    CSimConVarBase(const char* name,bool unrestricted);                       // 0x62ac50
    CSimConVarBase* AsVariable() override { return this; }                     // 0x62ac80
    CSimConVarInstanceBase& Instance(Sim&) const;                             // 0x87a370
    void Execute(Sim&,const ConsoleArgs&,SimCommandArgs) override;             // 0x861f50
    virtual std::unique_ptr<CSimConVarInstanceBase> Create() const=0;
    const unsigned mIndex;
};

template<class T> struct TSimConVarInstance final : CSimConVarInstanceBase {
    TSimConVarInstance(const std::string& name,const T& value)
        : CSimConVarInstanceBase(name),mValue(value) {}
    void Apply(const ConsoleArgs& args) override {
        TConVar<T>::ApplyArgs(mName.c_str(),mValue,args);
    }
    void* Value() override { return &mValue; }
    gpg::RRef Ref() override { return gpg::REF_MakeDynamic(&mValue); }
    T mValue;
};

template<class T> class TSimConVar final : public CSimConVarBase {
public:
    TSimConVar(const char* name,bool unrestricted,T value)
        : CSimConVarBase(name,unrestricted),mDefault(std::move(value)) {}
    std::unique_ptr<CSimConVarInstanceBase> Create() const override {
        return std::make_unique<TSimConVarInstance<T>>(mName,mDefault);
    }
    T& Get(Sim& sim) const { return *static_cast<T*>(Instance(sim).Value()); }
    const T mDefault;
};

void SIM_RegisterVariables();
bool& SIM_EnableQuickResearch(Sim&);                                         // 0x18e6b30
bool& SIM_RunOpponentAI(Sim&);                                              // 0x18d53c0
void SIM_Message(Sim&,const char* format,...);                                // 0x878e10
const char* SIM_CommandSender(const Sim&);                                     // 0x879400
bool SIM_CheckCheats(Sim&);                                                   // 0x87a0f0
void SIM_ExecuteCommand(Sim&,const char* text,SimCommandArgs={});             // 0x861fa0
} // namespace Moho
