#include "gpg/StreamBuf.h"
#include <cstdio>
#include <cstdlib>

static void Capture(const char*);
void PLAT_OutputDebugStringA(const char* data) { Capture(data); }

struct Debug : gpg::DebugOutputStreambuf {
    int Put(int c) { return sputc(char(c)); }
    int Overflow(int c) { return overflow(c); }
    int Flush() { return sync(); }
    int Left() { return int(epptr() - pptr()); }
};

struct Pipe : gpg::PipeBuf {
    int Overflow(int c) { return overflow(c); }
    int Flush() { return sync(); }
    int Write(const char* p, int n) { return int(sputn(p, n)); }
    int Read(char* p, int n) { return int(sgetn(p, n)); }
    int Peek() { return underflow(); }
    int Ready() { return int(showmanyc()); }
    int Visible() { return int(egptr() - gptr()); }
    int Left() { return int(epptr() - pptr()); }
};
#include "streambuf_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? atoi(argv[1]) : 5000); }
