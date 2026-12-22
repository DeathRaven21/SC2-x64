#pragma once
#include "specialdirs_fixture.h"
#include <array>
#include <cstdint>
#include <cwchar>
#include <vector>

namespace specialfiles {
using specialdirs::U;
using specialdirs::Check;
inline U run;
inline void Wide(const wchar_t* text) {
    std::putchar('[');
    while (*text) std::printf("%04x",U(*text++));
    std::putchar(']');
}
struct SearchData {
    struct Match { bool directory;std::wstring name; };
    U opened=0,lastError=0;
    struct Cursor {
        std::vector<Match> matches;
        U position=0;
        bool transient=false,open=false;
    } cursor[2];
    U Begin(const wchar_t* pattern) {
        std::putchar('F');
        Wide(pattern);
        bool nested=opened!=0;
        U index=nested?1:0;
        Cursor& c=cursor[index];
        Check(!c.open);
        c={};
        if (!nested) {
            c.matches={{true,L"beta"},{false,L"skip"},{true,L"Alpha"},{true,L"."},
                       {true,L".."}, {true,L"\\long directory name"},{true,L"beta"},{true,L"\u03b1"}};
            c.matches.resize(run%9);
        } else {
            c.matches={{false,L"a.old.ext"},{true,L"item.SFX"},{false,L"p\\x.12"},
                       {false,L".hidden"},{false,L"\u03b1 \u51fa.ext"},{false,L"noext"}};
            c.matches.resize((run+cursor[0].position)%7);
            c.transient=run%13==0;
        }
        if (c.matches.empty()) return ~0u;
        c.open=true;
        ++opened;
        return index+1;
    }
    const Match& Current(U h) const {
        Check(h==1 || h==2);
        auto& c=cursor[h-1];
        Check(c.open && c.position<c.matches.size());
        return c.matches[c.position];
    }
    bool Advance(U h) {
        Check(h==1 || h==2);
        auto& c=cursor[h-1];
        Check(c.open);
        std::printf("N%u",h);
        if (c.transient) {
            c.transient=false;
            lastError=5;
            return false;
        }
        lastError=18;
        return ++c.position<c.matches.size();
    }
    U Error() { std::printf("E%u",lastError);return lastError; }
    void End(U h) {
        std::printf("C%d",int(h));
        if (h==~0u) return;
        Check((h==1 || h==2) && cursor[h-1].open);
        cursor[h-1].open=false;
        --opened;
    }
};
inline U Size() { return run*0xe1557513u; }
inline std::uint64_t Time() { return (std::uint64_t(0xa524ce03u^run)<<32)|Size(); }
inline std::array<U,7> Date() { return {2023+run%3,1+run%12,1+run%28,run%7,run%24,run%60,(run+12)%60}; }
inline int Remove(U action,const wchar_t* names,U flags) {
    Check(!names[std::wcslen(names)+1]);
    std::printf("R%u/%x",action,flags);
    Wide(names);
    return 13;
}
inline bool Copy(const wchar_t* from,const wchar_t* to,bool fail) {
    Check(!fail);
    std::putchar('P');
    Wide(from);
    Wide(to);
    return run%4!=1;
}
constexpr const char error[]="synthetic copy failure";
constexpr const char script[]=R"(
function LOC(s)
    if s=='<LOC Engine0030>LastGame' then return 'Last local match' end
    assert(s=='<LOC Engine0020>My Games')
    return 'My Games'
end
local function dump(t)
    if type(t)~='table' then return tostring(t) end
    local s='{'
    for k,v in pairs(t) do s=s..k..'='..dump(v)..',' end
    return s..'}'
end
local types={'SaveGame','Replay','CampaignSave','SFT_Replay',2,'0','3',9,'Replay|2'}
local typ=types[1+(trial%#types)]
local profiles={'p','a long user profile','',7}
local p=profiles[1+((trial+math.floor(trial/4))%4)]
local file='my.saved.file'
result=GetSpecialFolder(typ)..'|'..GetSpecialFilePath(p,file,typ)
result=result..'|'..dump(GetSpecialFiles(typ))
result=result..'|'..dump(GetSpecialFileInfo(p,file,typ))
result=result..'|'..select('#',RemoveSpecialFile(p,file,typ))
result=result..'|'..select('#',RemoveProfileDirectories(p))
result=result..'|'..select('#',CopyCurrentReplay(p,'new copy'))
)";
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (run=0;run<n;++run) {
        specialdirs::Trial t{{run}};
        d.Setup(t);
        std::printf("%u ",run);
        auto result=d.Run("trial="+std::to_string(run)+" "+script);
        std::printf(" %s\n",result.c_str());
    }
    return 0;
}
} // namespace specialfiles