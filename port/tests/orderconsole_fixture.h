#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace orderconsole {
using U=std::uint32_t;
constexpr U width=64,height=32;
struct Command { U init,exit; const char* name; };
constexpr Command commands[]={
    {0x108a490,0x10bc070,"IssueCommand"},
    {0x108a4d0,0x10bc0a0,"StartCommandMode"},
    {0x108a510,0x10bc0d0,"KillSelectedUnits"},
    {0x108a550,0x10bc100,"DestroySelectedUnits"},
    {0x108a650,0x10bc1c0,"TeleportSelectedUnits"},
    {0x108a690,0x10bc1f0,"ProcessInfoPair"},
    {0x108ace0,0x10bc700,"ApplyCostumeSet"}
};
constexpr char setup[]=R"lua(
result=''
mode=''
details={}
function LOC(s) return 'session '..s end
function import(path)
    assert(path=='/lua/ui/game/commandmode.lua')
    return {
        GetCommandMode=function()
            result=result..'G'
            return mode,details
        end,
        StartCommandMode=function(m,d)
            result=result..'S'..m..'/'..d.name
            mode=m
            details=d
        end,
        EndCommandMode=function(cancelled)
            result=result..'E'..tostring(cancelled)
            mode=''
            details={}
        end
    }
end
)lua";
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Message(const char* s) { std::printf(" {%s}",s); }
inline void Packet(const char* bytes,U n) {
    std::printf(" /");
    for (U i=0;i<n;++i) std::printf("%02x",unsigned(static_cast<unsigned char>(bytes[i])));
}
inline void Fill(std::uint16_t* data) {
    for (U i=0;i<(width+1)*(height+1);++i)
        data[i]=std::uint16_t((i*1597+1849)%4096);
}
struct Plan {
    U i;
    U Mask() const { return i%8; }
    U Army() const { return i%5==1 ? ~0u : 0; }
    U Id(U j) const { return 12+j+(j==0 ? 0 : j==1 ? 0x100000 : 0xff00000); }
    U Layer(U j) const {
        U layers[]{0,1,2,4,8,16,3,24};
        return layers[(i/3+j)%8];
    }
    float Offset(U j) const { return float(int((i*51+j*7)%201)-100)*.125f; }
    U Caps(U j) const { return (i*43+(j*5))&15; }
    bool Active() const { return i%17!=0; }
    bool Water() const { return i%2!=0; }
    void Position(float* p) const {
        p[0]=float((i*39)%480+3)*.125f;
        p[1]=float((i*43)%120)*.25f;
        p[2]=float((i*61)%220+1)*.125f;
    }
};
template<class Host> int Run(int count) {
    for (U i=0;i<unsigned(count);++i) {
        std::printf("%u",i);
        Plan p{i};
        Host h(p);
        h.Execute("IssueCommand");
        h.Execute("IssueCommand unsupported");
        h.Execute("StartCommandMode order");
        h.Execute("StartCommandMode order RULEUCC_Move");
        h.Execute("StartCommandMode ORDER ruleucc_move");
        h.Execute("StartCommandMode order RULEUCC_Attack");
        h.Execute("StartCommandMode misc RULEUCC_Guard");
        h.Execute("IssueCommand sToP");
        h.Execute("IssueCommand PAUSE");
        h.Execute("IssueCommand dive");
        h.Execute("IssueCommand SiloBuildNuke");
        h.Execute("IssueCommand SiloBuildEMP");
        h.Execute("IssueCommand SiloBuildAntiNuke");
        h.Execute("IssueCommand SiloBuildRedirectNuke");
        h.Execute("ApplyCostumeSet Basic");
        h.Execute("ApplyCostumeSet \"Two words here\" ignored");
        h.Execute("KillSelectedUnits");
        h.Execute("DestroySelectedUnits");
        h.SetOwners(p);
        h.Execute("ApplyCostumeSet LongerCostumeSetName");
        h.Execute("ProcessInfoPair Key");
        h.Execute("ProcessInfoPair AssistMode On");
        h.Execute("ProcessInfoPair ALongerInfoPairName AnEvenLongerInfoPairValue ignore");
        h.Execute("TeleportSelectedUnits");
        h.End();
        std::puts("");
    }
    return 0;
}
} // namespace orderconsole
