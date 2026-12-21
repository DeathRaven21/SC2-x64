// port64_membufcopy.exe: runs tests/membufcopy_script.inc against the 64-bit port of the MemBuffer helpers.
#include "gpg/MemBuffer.h"
#include <cstdlib>
static gpg::MemBuffer<char> g_b[4];
static void A_copyBytes(int a, const char* bytes, unsigned n) { g_b[a] = gpg::CopyMemBuffer(bytes, n); }
static void A_copyBuffer(int a, int b) { g_b[a] = gpg::CopyMemBuffer(g_b[b]); }
static void A_sub(int a, int b, unsigned off, unsigned len) { g_b[a] = g_b[b].SubBuffer(off, len); }
static void A_drop(int a) { g_b[a] = gpg::MemBuffer<char>(); }
static const char* A_block(int s) { return g_b[s].mData.get(); }
static const char* A_begin(int s) { return g_b[s].mBegin; }
static unsigned A_size(int s) { return static_cast<unsigned>(g_b[s].Size()); }
static long A_count(int s) { return g_b[s].mData.use_count(); }
#include "membufcopy_script.inc"
int main(int argc, char** argv) {
    auto block = gpg::CopyMemBuffer("abc",3);
    auto invalid = block.SubBuffer(~0u,4);
    if (invalid.mBegin || invalid.Size() || invalid.mData != block.mData) return 2;
    if (block.SubBuffer(2,~0u).mBegin || invalid.SubBuffer(0,0).mBegin) return 3;
    if (block.SubBuffer(3,0).mBegin != block.mEnd) return 4;
    return RunScript(argc > 1 ? atoi(argv[1]) : 20000);
}
