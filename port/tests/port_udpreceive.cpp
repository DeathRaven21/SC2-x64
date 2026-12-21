#include "udp_native.h"
#include "../src/moho/NetPacketDump.h"

namespace udp {
void Dump() { owner->Dump(); }
void DumpPacket(U kind) {
    Moho::UDPPacket packet;
    packet.time=epoch;
    packet.size=15;
    packet.bytes[0]=char(kind);
    Moho::DumpNetPacket(packet,"Queued",epoch+723,Logging);
}
void End() { Finish(); }
}
#include "udpreceive_script.inc"

int main(int argc,char** argv) {
    udp::Run(argc>1?unsigned(std::atoi(argv[1])):256);
    // Native-only rejection of a truncated, one-byte envelope.
    udp::Begin(3,0,25,25);
    udp::pending.push_back({123,4444,"X"});
    udp::owner->ReceivePackets();
    UDP_CHECK(udp::position==1 && udp::owner->GetStats(10).entries.empty());
    udp::owner.reset();
}
