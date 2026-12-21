#include "gpg/PipeStream.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <future>
#include <thread>
#include <vector>

struct Pipe : gpg::PipeStream {
    bool Close(unsigned flags) { return VirtClose(Mode(flags)); }
};
#include "pipe_script.inc"

// Native synchronization only. Use a time limit to fail instead of hanging
// the suite if a flush/close notification is lost.
static void Concurrent() {
    using namespace std::chrono_literals;
    Pipe p;
    std::vector<char> src(262143), dest(src.size()+1);
    for (unsigned i = 0; i < src.size(); ++i) src[i] = char(i * 73);
    auto reader = std::async(std::launch::async, [&] {
        return p.VirtRead(dest.data(), unsigned(dest.size()));
    });
    for (unsigned i = 0; i < 65536; i += 4096)
        if (!p.VirtWrite(src.data()+i,4096)) abort();
    for (unsigned i = 65536; i < src.size(); ++i) {
        p.PutByte(src[i]);
        if (i % 5000 == 0 && !p.VirtFlush()) abort();
    }
    p.Close(2);
    if (reader.wait_for(5s) != std::future_status::ready || reader.get() != src.size() ||
        memcmp(src.data(),dest.data(),src.size()) || !p.VirtAtEnd()) abort();

    Pipe q;
    auto byte = std::async(std::launch::async, [&] { return q.GetByte(); });
    q.PutByte(char(233));
    if (byte.wait_for(1ms) == std::future_status::ready) abort();
    q.VirtFlush();
    if (byte.wait_for(5s) != std::future_status::ready || byte.get() != 233) abort();
}
int main(int argc, char** argv) {
    Concurrent();
    return Run(argc > 1 ? atoi(argv[1]) : 300);
}
