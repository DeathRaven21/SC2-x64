#include "lan_provider.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    lanprovider::Prepare();
    return lanprovider::Run<lanprovider::Original>(argc,argv);
}
