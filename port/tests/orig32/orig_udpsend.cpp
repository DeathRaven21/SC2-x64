#include "udp_log.h"
namespace udp {
void End() { CloseLog(); Finish(); }
}
#include "../udpsend_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    udp::Prepare();
    udp::PrepareLog();
    udp::Run(argc>1?unsigned(std::atoi(argv[1])):256);
}
