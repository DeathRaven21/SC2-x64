// port64_badcast.exe: runs tests/badcast_script.inc against the 64-bit port of gpg::BadRefCast.
#include "gpg/RType.h"
#include <cstdlib>
static std::string A_cast1(const char* prefix, const char* text) { gpg::BadRefCast e(prefix, text); return e.what(); }
static std::string A_cast2(const char* prefix, const char* from, const char* to) { gpg::BadRefCast e(prefix, from, to); return e.what(); }
#include "badcast_script.inc"
int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 3000); }
