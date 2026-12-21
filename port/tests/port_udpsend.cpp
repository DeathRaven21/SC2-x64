#include "udp_native.h"
namespace udp {
void End() { Finish(); }
}
#include "udpsend_script.inc"

int main(int argc,char** argv) {
    udp::Run(argc>1?unsigned(std::atoi(argv[1])):256);
    // Native-only guard for the reference's busy loop while the send
    // window is full with a flushed message that cannot move forward.
    udp::verbose=false;
    udp::Begin(2,0,25,25);
    auto p=udp::Incoming(123,4321);
    udp::Control c{};
    c.dataSequence=33;
    udp::Setup(p,c);
    udp::Send(p,0x42,"blocked");
    udp::Dispatch();
    UDP_CHECK(!udp::owner->SendPackets());
    udp::owner.reset();
}
