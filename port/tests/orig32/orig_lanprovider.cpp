#include "session_storage.h"
#include "lan_provider.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    storage32::Release(0xaf8ce0,0xaf8d50,0xaf8d54,0x415dc0);
    lanprovider::Prepare();
    return lanprovider::Run<lanprovider::Original>(argc,argv);
}
