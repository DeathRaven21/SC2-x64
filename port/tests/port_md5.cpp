// port64_md5.exe: runs tests/md5_script.inc against the 64-bit port of gpg MD5.
#include "gpg/MD5.h"
#include <cstdlib>
typedef gpg::MD5Context TCtx;
static TCtx g_c[3];
static TCtx* A_ctx(int c) { return &g_c[c]; }
static void A_init(int c) { g_c[c].Init(); }
static void A_update(int c, const void* p, unsigned n) { g_c[c].Update(p, n); }
static void A_final(int c, uint32_t* d) { g_c[c].Final(d); }
static std::string A_hex(const uint32_t* d) { return TCtx::Hex(d); }
#include "md5_script.inc"
int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 20000); }
