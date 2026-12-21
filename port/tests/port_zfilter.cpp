#include "gpg/ZLibOutputFilterStream.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

struct Sink : gpg::Stream {
    char buf[2050];
    bool fail;
    std::string committed;
    Sink(unsigned n, bool reject) : fail(reject) {
        mWritePos = mWriteStart = buf;
        mWriteEnd = buf+n;
    }
    bool VirtWrite(const char* p, unsigned n) override;
};
struct Filter : gpg::ZLibOutputFilterStream {
    Filter(Sink& s, int mode) : ZLibOutputFilterStream(s, mode) {}
    bool Close(unsigned flags) { return VirtClose(Mode(flags)); }
};
#include "zfilter_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? atoi(argv[1]) : 400); }
