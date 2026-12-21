#include "udp_log.h"
namespace udp {
// Set deterministic storage for fields untouched by the legacy constructor.
void* __cdecl Allocate(size_t n) {
    if (n==0x14b8 || n==0x4c8) return std::calloc(1,n);
    return std::malloc(n?n:1);
}
void Dump() { Call(0x4b8f70,{0,owner}); }
void DumpPacket(U kind) {
    U packet[12]{};
    Set(P(packet),8,epoch);
    packet[5]=15;
    packet[6]=kind;
    Call(0x4b5310,{0,0,P("Queued"),0,0,P(packet)},{Lo(epoch+723),Hi(epoch+723)});
}
void End() { CloseLog(); Finish(); }
}
#include "../udpreceive_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    udp::Prepare();
    udp::PrepareLog();
    HookJump(0xefe00e,udp::Fn(udp::Allocate));
    udp::Run(argc>1?unsigned(std::atoi(argv[1])):256);
}
