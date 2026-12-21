#include "udp_log.h"

namespace udp {
void BeginLog(bool enabled) {
    Begin(2,0,25,25);
    EnableLog(enabled);
}
void Emit(bool incoming,Q stamp,U ip,uint16_t port,const std::string& bytes) {
    if (LogEnabled())
        Call(0x4b8510,{0,U(incoming)},{owner,Lo(stamp),Hi(stamp),ip,port,P(bytes.data()),U(bytes.size())});
    Show('a',U(LogEnabled()));
}
void EndLog() {
    CloseLog();
    for (U q:{owner+0x5c,owner+0x7c}) Call(0x4b95a0,{q});
    std::free(reinterpret_cast<void*>(owner));
}
} // namespace udp

#include "../udplog_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    udp::Prepare();
    udp::PrepareLog();
    udp::Run(argc>1?std::atoi(argv[1]):256);
}
