// port64_membuf.exe: runs tests/membuf_script.inc against the 64-bit port of gpg::Stream / gpg::MemBufferStream.
#include "gpg/MemBufferStream.h"
#include <cstdlib>
#include <cstring>

typedef gpg::Stream MStream;
static void Fill(char* p, unsigned n, uint32_t seed);
static uint32_t Fnv(const char* p, unsigned n);
static MStream* M_newBase() { return new gpg::Stream(); }
static MStream* M_new1(unsigned capacity) { return new gpg::MemBufferStream(capacity); }
static MStream* M_new2(unsigned size, unsigned length, uint32_t seed) { gpg::MemBuffer<char> b = gpg::AllocMemBuffer(size); Fill(b.mBegin, size, seed); return new gpg::MemBufferStream(b, length); }
static MStream* M_new3(unsigned size, uint32_t seed) { gpg::MemBuffer<char> b = gpg::AllocMemBuffer(size); Fill(b.mBegin, size, seed); return new gpg::MemBufferStream(gpg::MemBuffer<const char>(b)); }
static void M_delete(MStream* s) { delete s; }
static long long M_tell(MStream* s, int mode) { return s->VirtTell(static_cast<gpg::Stream::Mode>(mode)); }
static long long M_seek(MStream* s, int mode, int origin, long long off) { return s->VirtSeek(static_cast<gpg::Stream::Mode>(mode), static_cast<gpg::Stream::SeekOrigin>(origin), off); }
static unsigned M_read(MStream* s, char* b, unsigned n) { return s->VirtRead(b, n); }
static unsigned M_readNB(MStream* s, char* b, unsigned n) { return s->VirtReadNonBlocking(b, n); }
static void M_unget(MStream* s, int c) { s->VirtUnGetByte(c); }
static int M_atEnd(MStream* s) { return s->VirtAtEnd(); }
static int M_write(MStream* s, const char* b, unsigned n) { return s->VirtWrite(b, n); }
static int M_flush(MStream* s) { return s->VirtFlush(); }
static int M_close(MStream* s, int mode) { return s->VirtClose(static_cast<gpg::Stream::Mode>(mode)); }
static uint32_t M_state(MStream* s, int* v) {
    gpg::MemBufferStream* m = static_cast<gpg::MemBufferStream*>(s);
    v[0] = static_cast<int>(m->mReadPos - m->mReadStart); v[1] = static_cast<int>(m->mReadEnd - m->mReadStart);
    v[2] = static_cast<int>(m->mWritePos - m->mWriteStart); v[3] = static_cast<int>(m->mWriteEnd - m->mWriteStart);
    v[4] = static_cast<int>(m->mOutput.mEnd - m->mOutput.mBegin);
    return Fnv(m->mReadStart, static_cast<unsigned>(v[1]));
}

#include "membuf_script.inc"

int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 20000); }
