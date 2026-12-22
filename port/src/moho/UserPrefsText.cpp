#include "UserPrefs.h"
#include "LuaDiagnostic.h"
#include "LuaTable.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <ostream>
#include <unordered_set>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct TextOutput {
    std::ostream& stream;
    void operator()(const std::string& s) const { stream<<s; }
    void operator()(const char* s) const { stream<<s; }
    void operator()(char c) const { stream<<c; }                               // 0xacf1f0
};
struct LogOutput {
    void operator()(const std::string& s) const { (*this)(s.c_str()); }
    void operator()(const char* s) const { gpg::LOG_Printf("%s",s); }
    void operator()(char c) const { char s[]={c,0}; (*this)(s); }
};
std::string AsString(const LuaObject& value) {
    auto* L=value.State();
    int top=lua_gettop(L);
    const char* s=value.PushArgument().ToString();
    std::string text=s?s:"";
    lua_settop(L,top);
    return text;
}
const void* TableIdentity(const LuaObject& table) {
    auto* L=table.State();
    table.Push();
    auto* id=lua_topointer(L,-1);
    lua_pop(L,1);
    return id;
}

// Both writers walk the VM's table order. Numeric keys represent unnamed
// list entries. Only string keys emit an assignment, quoted when necessary.
template<class Sink> struct Writer {
    Sink out;
    std::unordered_set<const void*> active;
    void Pair(const LuaObject& key,const LuaObject& value,const std::string& indent) {
        if (key.Type()==LUA_TSTRING) {
            auto name=AsString(key);
            if (gpg::STR_IsIdentifier(name.c_str())) out(name);
            else {
                out('[');
                out(LuaQuoteString(name.c_str()));
                out(']');
            }
            out(" = ");
        }
        switch (value.Type()) {
        case LUA_TBOOLEAN: {
            auto arg=value.PushArgument();
            bool flag=arg.ToBoolean();
            lua_pop(value.State(),1);
            out(flag?"true":"false");
            break;
        }
        case LUA_TNUMBER: out(AsString(value)); break;
        case LUA_TSTRING: out(LuaQuoteString(AsString(value).c_str())); break;
        case LUA_TTABLE: {
            auto id=TableIdentity(value);
            if (active.size()>=128 || !active.insert(id).second)
                throw LuaRuntimeError("Invalid preference table nesting");
            out("{");
            std::string inner=indent+"    ";
            bool first=true;
            for (LuaTableIterator it(value);it;++it) {
                if (!first) out(',');
                first=false;
                out('\n');
                out(inner);
                Pair(it.Key(),it.Value(),inner);
            }
            if (first) out(" }");
            else {
                out('\n');
                out(indent);
                out('}');
            }
            active.erase(id);
            break;
        }
        }
    }
    void Write(const LuaObject& root) {
        for (LuaTableIterator it(root);it;++it) {
            Pair(it.Key(),it.Value(),"");
            out('\n');
        }
    }
};
} // namespace
void CUserPrefs::WriteText(std::ostream& stream) const {                         // 0xac9050
    Writer<TextOutput>{{stream},{}}.Write(root);
}
void CUserPrefs::Log() const {                                                // 0xac95f0
    Writer<LogOutput>{{},{}}.Write(root);
}
} // namespace Moho
