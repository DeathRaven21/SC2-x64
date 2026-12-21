#include "recon_events_native.h"

int main(int argc,char** argv) {
    return reconevents::RunChanges<reconevents::Events>(argc>1?std::atoi(argv[1]):256);
}
