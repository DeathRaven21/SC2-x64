#pragma once
#include "saveloadfiles_fixture.h"
#include <cwchar>

namespace saveloadmanager {
using namespace saveloadfiles;
inline U calls;
inline bool Controller() { return (i&2)!=0; }
inline bool Manager() { return (i&4)!=0; }
inline bool HasCaption() { return i%3!=0; }
inline std::string Localized(const char* group,const char* key) {
    if (!group) { Check(!std::strcmp(key,"dialog_ok"));return "Got it"; }
    Check(!std::strcmp(group,"save_load_menu"));
    if (!std::strcmp(key,"InvalidFormat")) return "Bad save %s (%s)";
    if (!std::strcmp(key,"Unknown")) return key;
    if (!std::strcmp(key,"save_failed")) return "Cannot save [%s]";
    if (!*key) return "Error reading [%s] [%s]";
    return std::string("menu.")+key;
}
inline bool Inspect(const std::string& path,Stamp& value) {
    if (path.find(Name())==std::string::npos) return Attributes(path,value);
    std::printf(" exists[%s]",path.c_str());
    value=0;
    return (i>>(calls++%5))&1;
}
inline int Remove(U op,const wchar_t* path,U flags) {
    Check(op==3 && flags==0x454 && !path[std::wcslen(path)+1]);
    std::printf(" remove[%ls]",path);
    return i%3;
}
inline bool SaveRequest(const std::string& path) {
    std::printf(" save[%s]",path.c_str());
    return (i&32)!=0;
}
inline bool LoadRequest(const std::string& path,std::string& error,std::string& detail) {
    std::printf(" load[%s]",path.c_str());
    switch (i%7) {
    case 0: error="InvalidFormat";detail="Unexpected version number";return false;
    case 1: error="Unknown";return false;
    case 2: detail="Bad record";return false;
    default:return true;
    }
}
inline void Dialog(const char* text,const char* a,const char* b,bool first,bool second,bool wait) {
    std::printf(" dialog[%s][%s][%s]%d%d%d",text,a?a:"-",b?b:"-",first,second,wait);
}
inline void Stats(bool on) { Check(on);std::printf(" stats"); }
inline void Hidden() { std::printf(" hide"); }
inline void Closed() { std::printf(" close"); }
inline void Refresh() { std::printf(" refresh"); }
inline void Focus() { std::printf(" focus"); }
inline void Warning(const char* text) { std::printf(" log[%s]",text); }
inline constexpr auto script=R"(
result=''
scenario={description='SC2_CA_U01'}
function LOC(t)
    if t=='Operation' then return 'Localized campaign operation' end
    result=result..'<'..t..'>'
    return 'L('..t..')'
end
function import(path)
    if path=='/lua/user/prefs.lua' then return {GetCurrentProfile=function() return {Name=profile} end} end
    if path=='/maps/SC2_CA_U01/SC2_CA_U01_OpStrings.lua' then return {OPERATION_NAME='Operation'} end
    assert(path=='/lua/ui/file_validation.lua')
    return {GetFilenameValidationMessage=function(s)
        result=result..'?'..s
        return s=='invalid' and 'filename disallowed' or ''
    end}
end
)";
template<class Probe> int Run(int argc,char** argv) {
    U trials=argc>1?U(std::atoi(argv[1])):256;
    for (i=0;i<trials;++i) {
        calls=0;
        Generate();
        std::printf("%u",i);
        Probe p;
        p.Delete(Name());
        p.Reply(i%4==0?0:1);
        p.Save("invalid");
        p.Save(Name());
        p.Reply((i>>3)&1);
        p.Finished((i&8)!=0);
        p.Reply(0);
        p.Load(Name());
        p.Delete(Name());
        p.Reply((i>>4)&1);
        if (Campaign()) p.Continue();
        p.Dump();
    }
    return 0;
}
} // namespace saveloadmanager
