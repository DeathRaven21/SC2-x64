#pragma once
#include "LuaObject.h"
#include "gpg/TimedMutex.h"

namespace Moho {

struct SFootprint;
struct ISpec {
    virtual ~ISpec()=default;
    virtual int NextBlueprintOrdinal()=0;                                      // +0x18
    virtual LuaObject GetBlueprint(lua_State*,int ordinal)=0;                 // +0xd8
    virtual bool ResolveName(std::string&) { return false; }                  // +0xd4
    virtual const SFootprint* ClosestFootprint(const SFootprint&,const char*) { return nullptr; } // +0x24
    // Lightweight specs without a private script state share a fallback lock.
    // The concrete rules override this with their own per-state mutex.
    virtual gpg::TimedMutex& GetMutex() {                                    // +0xdc
        static gpg::TimedMutex fallback;
        return fallback;
    }
};

class RBlueprint : public gpg::RObject {
public:
    RBlueprint(const std::string& name,ISpec* spec);                           // 0x55b380
    ~RBlueprint() override;                                                    // 0x547430 / 0x55b460
    RBlueprint(const RBlueprint&)=delete;
    RBlueprint& operator=(const RBlueprint&)=delete;
    virtual void PostLoad() {}                                                // 0x55b9d0
    static int InstanceCount();                                               // 0x5488b0
    void Load(LuaObject&);                                                    // 0x55b480
    LuaObject GetLuaObject(lua_State*) const;                                 // 0x55b530

    ISpec* mSpec;                                                              // borrowed
    std::string mBlueprintId;
    std::string mDescription;
    std::string mSource;
    int mBlueprintOrdinal;
};

void BLUEPRINT_RegisterReflection();
} // namespace Moho
