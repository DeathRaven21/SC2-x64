#include "../src/moho/UserPrefs.h"
#include "../src/moho/LuaTable.h"
#include "userprefs_fixture.h"
extern "C" {
#include <lua.h>
}
namespace prefstest {
using namespace Moho;
struct Native {
    CUserPrefs store;
    lua_State* L=store.State();
    explicit Native(U) {}
    void Verify() {
        Check(!store.HasFile() && store.Directory().empty() && store.FileName().empty());
        Check(LuaIsTable(store.Root()) && !lua_gettop(L));
    }
    bool Boolean(const std::string& k,bool d) { return store.ReadBool(k,d); }
    int Integer(const std::string& k,int d) { return store.ReadInt(k,d); }
    float Number(const std::string& k,float d) { return store.ReadFloat(k,d); }
    U Hex(const std::string& k,U d) { return store.ReadHex(k,d); }
    std::string Text(const std::string& k,const std::string& d) { return store.ReadString(k,d); }
    Strings List(const std::string& k,const Strings& d) { return store.ReadList(k,d); }
    void PutBool(const std::string& k,bool v) { store.WriteBool(k,v); }
    void PutInt(const std::string& k,int v) { store.WriteInt(k,v); }
    void PutFloat(const std::string& k,float v) { store.WriteFloat(k,v); }
    void PutHex(const std::string& k,U v) { store.WriteHex(k,v); }
    void PutString(const std::string& k,const std::string& v) { store.WriteString(k,v); }
    void PutList(const std::string& k,const Strings& v) { store.WriteList(k,v); }
    void Object(const std::string& k,const std::string& value) {
        // Exercise a real copy from an independent user state and release
        // that state before reading the profile back.
        ScriptState user;
        Check(!user.Run("input="+value,"@profile"));
        lua_getglobal(user.Get(),"input");
        store.WriteObject(k,LuaObject(user.Get(),-1));
        lua_pop(user.Get(),1);
    }
    std::string Option(const std::string& k) {
        auto value=store.Option(k);
        Check(value.State()==L && value.Push());
        const char* text=lua_tostring(L,-1);
        std::string s=text?text:"";
        lua_pop(L,1);
        return s;
    }
};
} // namespace prefstest
int main(int argc,char** argv) { return prefstest::Run<prefstest::Native>(argc,argv); }
