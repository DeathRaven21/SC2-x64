#include "LuaLog.h"
#include "ConsoleOutput.h"
#include "gpg/Log.h"
extern "C" {
#include <lua.h>
}
#include <string>

namespace Moho {
namespace {
void PrintLine(const char* text) { ConsolePrint("%s",text); }                   // 0x501b40
void LogLine(const char* text) { gpg::LOG_Printf("%s",text); }                  // 0x501bf0
void Ignore(const char*) {}                                                    // 0x501ca0, 0x501d50

// The original passed the accumulated text to a printf sink with no
// variadic arguments. Keep escaped percent pairs without treating arbitrary
// Lua strings as format strings.
void WriteFormatted(std::string& line,void (*output)(const char*)) {
    std::size_t n=0;
    for (std::size_t i=0;i<line.size();++i) {
        line[n++]=line[i];
        if (line[i]=='%' && line[i+1]=='%') ++i;
    }
    line.resize(n);
    output(line.c_str());
}

template<class Output>
void Append(std::string& line,unsigned char c,Output output) {                 // 0x5018a0
    if (c=='\n') {
        output(line);
        line.clear();
    } else if (c=='\t') {
        line.append(((line.size()-1)&7)+1,' ');
    } else if (c>=32) {
        line.push_back(char(c));
    } else {
        line.push_back('\\');
        line.push_back('0');
        line.push_back(char('0'+(c>>3)));
        line.push_back(char('0'+(c&7)));
    }
}

template<class Output>
bool Format(lua_State* L,unsigned char separator,Output output) {               // 0x501950
    int count=lua_gettop(L);
    lua_pushliteral(L,"tostring");                                             // 0x50afb0
    lua_rawget(L,LUA_GLOBALSINDEX);
    std::string line;
    for (int i=1;i<=count;++i) {
        if (i>1) Append(line,separator,output);
        int type=lua_type(L,i);
        bool convert=type!=LUA_TSTRING && type!=LUA_TNUMBER;
        if (convert) {
            lua_pushvalue(L,count+1);
            lua_pushvalue(L,i);
            if (lua_pcall(L,1,1,0)) return false;                              // 0x50b860
        }
        auto* text=lua_tostring(L,convert ? -1 : i);
        if (!text) {
            lua_pushliteral(L,"tostring must return a string");
            return false;
        }
        while (*text) Append(line,static_cast<unsigned char>(*text++),output);
        if (convert) lua_pop(L,1);
    }
    if (!line.empty()) output(line);
    lua_pop(L,1);
    return true;
}

int Write(lua_State* L,unsigned char separator,void (*output)(const char*)) {
    if (Format(L,separator,[output](std::string& s){ WriteFormatted(s,output); })) return 0;
    return lua_error(L);
}
int Print(lua_State* L) { return Write(L,'\t',PrintLine); }                     // 0x501b50
int Log(lua_State* L) { return Write(L,0,LogLine); }                            // 0x501c00
int Warn(lua_State* L) { return Write(L,0,Ignore); }                            // 0x501cb0
int Spew(lua_State* L) { return Write(L,0,Ignore); }                            // 0x501d60
} // namespace

int LuaPrintLines(lua_State* L,void (*output)(lua_State*,const char*)) {
    // Simulation print passes the line through "%s" so percent pairs
    // here are data, including those produced by tostring.
    if (Format(L,'\t',[=](std::string& line){ output(L,line.c_str()); })) return 0;
    return lua_error(L);
}

const LuaBinding LuaPrintBinding{"print","Print a log message",Print};
const LuaBinding LuaLogBindings[3]{
    {"LOG","Print a log message",Log},
    {"WARN","Pop up a warning dialog",Warn},
    {"SPEW","Spew to log",Spew}
};
void RegisterLuaLog(lua_State* L) { RegisterLuaBindings(L,LuaLogBindings,3,nullptr); }
void RegisterLuaPrint(lua_State* L) { RegisterLuaBindings(L,&LuaPrintBinding,1,nullptr); }

} // namespace Moho
