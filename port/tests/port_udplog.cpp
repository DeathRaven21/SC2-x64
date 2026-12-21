#include "udp_log_native.h"

namespace udp {
static struct Owner final : Moho::CNetNullConnector {
    uint16_t LocalPort() const override { return localPort; }
} owner;
static std::unique_ptr<Moho::NetPacketLog> writer;
void BeginLog(bool enabled) {
    writer=std::make_unique<Moho::NetPacketLog>(enabled?&logHost:nullptr);
}
void Emit(bool incoming,Q stamp,U ip,uint16_t port,const std::string& bytes) {
    writer->Write(owner,incoming,stamp,ip,port,bytes.data(),U(bytes.size()));
    Show('a',U(writer->Enabled()));
}
void EndLog() { writer.reset(); }
} // namespace udp

#include "udplog_script.inc"
int main(int argc,char** argv) { udp::Run(argc>1?std::atoi(argv[1]):256); }
