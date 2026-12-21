#pragma once
#include "NetPacket.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <string>

namespace Moho {
inline std::string NetConnectionStateName(unsigned state) {
    static const char* names[]={"Pending","Connecting","Answering","Established","TimedOut","Errored"};
    return state<6 ? names[state] : gpg::STR_Printf("??? (%d)",int(state));
}
inline int NetLogDelta(int64_t a,int64_t b) {
    // The %d specifiers in these diagnostics consume only the low word.
    return int32_t(uint32_t(a)-uint32_t(b));
}
inline void NetDumpLine(const char* line) { gpg::LOG_Printf("%s",line); }

// 0x4ab3d0. Keep the original fallback punctuation for unknown types.
template<uint32_t Version,class Log=void(*)(const char*)>
void DumpNetPacket(const NetPacket<Version>& p,const char* label,int64_t now,Log log=NetDumpLine) {
    static const char* kinds[]={"CONNECT","ANSWER","RESETSERIAL","SERIALRESET",
                                "DATA","ACK","KEEPALIVE","GOODBYE"};
    auto line=[&](const char* format,auto... args) {
        log(gpg::STR_Printf(format,args...).c_str());
    };
    line("      %s %7dusec ago:",label,NetLogDelta(now,p.time));
    line("        length=%d bytes",int(p.size));
    line("        resend count=%d",p.tries);
    auto type=p.Type();
    if (type<8) line("        type=%s",kinds[type]);
    else if (Version==3 && type==8) line("        type=NATTRAVERSAL");
    else line("        type=?[%d)",int(type));
    line("        early mask=%08x",p.Mask());
    line("        serial number=%d",int(p.Sequence()));
    line("        in response to=%d",int(p.AckNumber()));
    line("        sequence number=%d",int(p.DataNumber()));
    line("        expected sequence number=%d",int(p.Expected()));
    line("        payload length=%d",int(p.Length()));
}
} // namespace Moho
