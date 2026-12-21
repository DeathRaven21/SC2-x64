// port64_filestream.exe: runs tests/filestream_script.inc against the 64-bit port of gpg::FileStream.
#include "gpg/FileStream.h"
#include <cstdlib>

typedef gpg::FileStream FStream;
static const char kFile[] = "tmp_filestream_port.bin";
static FStream* F_open(const char* name, int mode, unsigned options) { return new gpg::FileStream(name, static_cast<gpg::Stream::Mode>(mode), options); }
static void F_delete(FStream* s) { delete s; }
static long long F_tell(FStream* s, int mode) { return s->VirtTell(static_cast<gpg::Stream::Mode>(mode)); }
static long long F_seek(FStream* s, int mode, int origin, long long off) { return s->VirtSeek(static_cast<gpg::Stream::Mode>(mode), static_cast<gpg::Stream::SeekOrigin>(origin), off); }
static unsigned F_read(FStream* s, char* b, unsigned n) { return s->VirtRead(b, n); }
static int F_atEnd(FStream* s) { return s->VirtAtEnd(); }
static int F_write(FStream* s, const char* b, unsigned n) { return s->VirtWrite(b, n); }
static int F_flush(FStream* s) { return s->VirtFlush(); }
static int F_close(FStream* s, int mode) { return s->VirtClose(static_cast<gpg::Stream::Mode>(mode)); }
static void F_state(FStream* s, int* v) {
    v[0] = static_cast<int>(s->mModes);
    v[1] = static_cast<int>(s->mReadPos - s->mReadStart); v[2] = static_cast<int>(s->mReadEnd - s->mReadStart);
    v[3] = static_cast<int>(s->mWritePos - s->mWriteStart); v[4] = static_cast<int>(s->mWriteEnd - s->mWriteStart);
}

#include "filestream_script.inc"

int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 3000); }
