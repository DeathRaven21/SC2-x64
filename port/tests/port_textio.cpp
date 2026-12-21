// port64_textio.exe: runs tests/textio_script.inc against the 64-bit port of the gpg text reader and writer.
#include "gpg/TextIO.h"
#include "gpg/MemBufferStream.h"
#include <cstdlib>
#include <cstring>
#include <string>
static gpg::MemBufferStream* g_s; static gpg::TextReader* g_r; static gpg::TextWriter* g_w;
static void A_openReader(const std::string& input, bool translate) {
    gpg::MemBuffer<char> b = gpg::AllocMemBuffer(static_cast<unsigned>(input.size()));
    memcpy(b.mBegin, input.data(), input.size());
    g_s = new gpg::MemBufferStream(gpg::MemBuffer<const char>(b)); g_r = new gpg::TextReader(g_s, translate);
}
static int A_readChar() { return g_r->ReadChar(); }
static std::string A_readLine() { return g_r->ReadLine(); }
static void A_closeReader() { delete g_r; delete g_s; }
static void A_openWriter(int mode, unsigned capacity) { g_s = new gpg::MemBufferStream(capacity); g_w = new gpg::TextWriter(g_s); g_w->mMode = mode; }
static void A_writeChar(char c) { g_w->WriteChar(c); }
static void A_writeBuffer(const char* p, unsigned n) { g_w->Write(p, n); }
static void A_writeString(const char* s) { g_w->Write(std::string(s)); }
static void A_printf(int v, const char* s) { g_w->Printf("%d:%s|", v, s); }
static void A_newline() { g_w->WriteNewline(); }
static std::string A_written() { return std::string(g_s->mWriteStart, static_cast<size_t>(g_s->mWritePos - g_s->mWriteStart)); }
static void A_closeWriter() { delete g_w; delete g_s; }
#include "textio_script.inc"
int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 20000); }
