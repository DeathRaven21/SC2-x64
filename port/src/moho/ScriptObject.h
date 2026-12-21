#pragma once
#include "LuaObject.h"
#include "WeakObject.h"
#include "gpg/RPointerType.h"

namespace Moho {

// The Lua table retains a userdata with a CScriptObject* slot. Its value
// becomes null at destruction. As with LuaObject, destroy all native
// objects before closing the script state.
class CScriptObject : public gpg::RObject, public WeakObject {                   // 0x1348608
public:
    CScriptObject();                                                            // 0x4fb060
    explicit CScriptObject(const LuaObject& prototype,const LuaObject& a={},
                           const LuaObject& b={},const LuaObject& c={});         // 0x4fb100
    ~CScriptObject() override;                                                  // 0x4fb400
    virtual std::string Describe() const;                                       // 0x4fb1a0

    bool Initialize(const LuaObject& prototype,const LuaObject& a={},
                    const LuaObject& b={},const LuaObject& c={});                // 0x4fb1d0
    bool Attach(const LuaObject& table);                                        // 0x4fb3a0
    LuaObject Get(const char* name) const;                                      // 0x4fb540
    // The first absent argument terminates the list. A bound Lua nil is
    // present. A failed or missing method leaves the previous results intact.
    bool Call(const char* method,std::vector<LuaObject>& results,
              const LuaObject& a={},const LuaObject& b={},const LuaObject& c={},
              const LuaObject& d={},const LuaObject& e={});                      // 0x4fb630
    const LuaObject& Table() const { return mTable; }
    const LuaObject& Holder() const { return mHolder; }

    static CScriptObject* Find(lua_State*,int index);                           // 0x4fc530
    static CScriptObject* Find(lua_State*,int index,bool* hasHolder);
    static CScriptObject* FromWeakHead(WeakLink** head) {
        return static_cast<CScriptObject*>(reinterpret_cast<WeakObject*>(head));
    }
    static int InstanceCount();                                                // 0x4fbff0
    static void RegisterReflection();                                           // 0x4faf20
    static void Register(lua_State*);
    static const LuaBinding IsDestroyed;
private:
    friend struct CScriptObjectSerializer;
    void Detach();
    LuaObject mHolder;                                                         // x86 +0x0c
    LuaObject mTable;                                                          // x86 +0x20
};

} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::CScriptObject>
    = ".PAVCScriptObject@Moho@@";
} // namespace gpg
