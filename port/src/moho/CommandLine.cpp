#include "CommandLine.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace Moho {

CommandLine::CommandLine(int argc,const char* const* argv) {
    for (int i=1;i<argc;++i) mArguments.emplace_back(argv[i]);
}

std::size_t CommandLine::FirstValue(const char* option,int count) const { // 0x41f790
    if (!option || count<0 || std::size_t(count)>=mArguments.size()) return std::string::npos;
    const auto end=mArguments.size()-std::size_t(count);
    for (std::size_t i=0;i<end;++i)
        if (!_stricmp(mArguments[i].c_str(),option)) return i+1;
    return std::string::npos;
}

bool CommandLine::Find(const char* option,int count,std::vector<std::string>* out) const {
    const auto first=FirstValue(option,count);
    if (first==std::string::npos) return false;
    if (out) {
        out->clear(); // 0x41fd70
        for (int i=0;i<count;++i) out->push_back(mArguments[first+i]);
    }
    return true;
}

std::string CommandLine::Join() const { // 0x41f8b0
    std::string result;
    for (const auto& arg:mArguments) {
        result+=arg;
        result+=' ';
    }
    return gpg::STR_ChopLast(result.c_str(),0);
}

int CommandLine::GetArg(lua_State* state) { // 0x41f9a0, 0x41fa10
    const auto& cmd=*static_cast<CommandLine*>(LuaBindingContext(state));
    const auto* option=LuaArgument(state,1).ToString();
    if (option) {
        if (cmd.log) cmd.log(option);
        else gpg::LOG_Printf("%s",option);
    }
    const int count=LuaArgument(state,2).ToInteger();
    const auto first=cmd.FirstValue(option,count);
    if (first==std::string::npos) {
        // 0xecbad0 constructs the LuaPlus boolean object.
        lua_pushboolean(state,0);
        return 1;
    }
    lua_createtable(state,count,0);
    const int table=lua_gettop(state);
    // 0xecbfb0 looks up table.insert for every argument. Use absolute
    // positions so Lua callbacks cannot change the destination slot.
    for (int i=0;i<count;++i) {
        lua_getglobal(state,"table");
        lua_getfield(state,-1,"insert");
        lua_pushvalue(state,table);
        lua_pushinteger(state,i+1);
        lua_pushstring(state,cmd.mArguments[first+i].c_str());
        lua_call(state,3,0);
        lua_pop(state,1);
    }
    return 1;
}
int CommandLine::HasArg(lua_State* state) { // 0x41fc30, 0x41fca0
    const auto& cmd=*static_cast<CommandLine*>(LuaBindingContext(state));
    lua_pushboolean(state,cmd.Find(LuaArgument(state,1).ToString()));
    return 1;
}

const LuaBinding CommandLine::bindings[2]={ // 0x41f9b0, 0x41fc40
    {"GetCommandLineArg","CommandArgTable GetCommandLineArg(option, number)",GetArg},
    {"HasCommandLineArg","HasCommandLineArg(option)",HasArg}
};
void CommandLine::Register(lua_State* state) {
    RegisterLuaBindings(state,bindings,2,this);
}

} // namespace Moho
