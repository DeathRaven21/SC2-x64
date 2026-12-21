#include "LuaDiagnostic.h"
#include "gpg/Log.h"
#include <cstring>
#include "gpg/RType.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lobject.h>
}

namespace Moho {

std::string LuaQuoteString(const char* text) {
    const char quote=std::strchr(text,'\'') ? '"' : '\'';
    std::string out(1,quote);
    for (;*text;++text) {
        const char c=*text;
        if (c==quote || c=='\\') out+='\\';
        if (c=='\n') out+="\\n";
        else if (c=='\t') out+="\\t";
        else if (c>=32 && c<=126) out+=c;
        else out+=gpg::STR_Printf("\\%03d",int(static_cast<signed char>(c)));
    }
    out+=quote;
    return out;
}

std::string LuaTraceback(lua_State* L) {
    // LuaPlus uses 512 bytes for a source name. Recreate it from the
    // full source instead of the shorter Lua 5.1 lua_Debug buffer.
    std::string trace="stack traceback:";
    lua_Debug frame{};
    for (int i=0;i<10 && lua_getstack(L,i,&frame) && lua_getinfo(L,"nSl",&frame);++i) {
        char file[512];
        luaO_chunkid(file,frame.source,sizeof file);
        // Each LuaPlus formatted fragment has its own 512-byte buffer.
        auto append=[&](const std::string& part) { trace.append(part,0,511); };
        append(std::string("\n\t")+file+':');
        if (frame.currentline>0) trace+=std::to_string(frame.currentline)+':';
        if (frame.name && *frame.name) {
            append(std::string(" in function '")+frame.name+'\'');
        } else if (*frame.what=='C' || *frame.what=='t') {
            trace+=" ?";
        } else {
            // Anonymous top-level Lua frames report their definition at 0.
            append(std::string(" in function <")+file+':'+std::to_string(frame.linedefined)+'>');
        }
    }
    return trace;
}

void LogLuaTraceback(lua_State* L) {
    gpg::LOG_Write(1,LuaTraceback(L).c_str());
}

void LuaSetEnum(lua_State* L,const gpg::RRef& ref,const char* text) {
    if (ref.mType->SetLexical(ref,text)) return;
    luaL_where(L,0);
    {
        std::string error="Invalid enum value ";
        error+=text;
        error+="\nValid Options are:\n";
        for (const auto& option:static_cast<const gpg::REnumType*>(ref.mType)->mEnums) {
            error+="   ";
            error+=option.mName;
            error+='\n';
        }
        if (error.size()>511) error.resize(511);
        error+='\n';
        error+=LuaTraceback(L);
        lua_pushlstring(L,error.data(),error.size());
    }
    lua_concat(L,2);
    lua_error(L);
}

} // namespace Moho
