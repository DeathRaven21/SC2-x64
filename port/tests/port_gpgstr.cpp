// port64_gpgstr.exe: runs tests/gpgstr_script.inc against the 64-bit port of the gpg string helpers.
#include "gpg/Str.h"
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

static unsigned S_decode(const char* s, unsigned* used) { wchar_t c = 0; const char* e = gpg::STR_DecodeUtf8Char(s, &c); *used = static_cast<unsigned>(e - s); return static_cast<unsigned short>(c); }
static int S_encode(unsigned short c, int lim, char* buf) { return static_cast<int>(gpg::STR_EncodeUtf8Char(static_cast<wchar_t>(c), lim ? buf + lim : nullptr, buf) - buf); }
static int S_len(const char* s) { return gpg::STR_Utf8Len(s); }
static std::vector<unsigned short> S_u2w(const char* s) { std::wstring w = gpg::STR_Utf8ToWide(s); return std::vector<unsigned short>(w.begin(), w.end()); }
static std::string S_w2u(const unsigned short* w) { return gpg::STR_WideToUtf8(reinterpret_cast<const wchar_t*>(w)); }
static std::string S_sub(const char* s, int start, int count) { return gpg::STR_Utf8SubString(s, start, count); }
static int S_off(const char* s, int n) { return gpg::STR_Utf8ByteOffset(s, n); }
static std::string S_trim(const char* s) { return gpg::STR_Trim(s); }
static std::string S_upper(const char* s) { return gpg::STR_ToUpper(s); }
static std::string S_lower(const char* s) { return gpg::STR_ToLower(s); }
static std::string S_chop(const char* s, char c) { return gpg::STR_ChopLast(s, c); }
static int S_xtoi(const char* s) { return gpg::STR_Xtoi(s); }
static int S_atoi(const char* s) { return gpg::STR_Atoi(s); }
static int S_ends(const char* t, const char* s) { return gpg::STR_EndsWith(t, s); }
static int S_endsi(const char* t, const char* s) { return gpg::STR_EndsWithNoCase(t, s); }
static int S_ident(const char* s) { return gpg::STR_IsIdentifier(s); }
static int S_wild(const char* t, const char* p) { return gpg::STR_WildMatch(t, p); }
static std::string S_printf(const char* f, int v, const char* s, bool stringOnly) {
    if (stringOnly) return gpg::STR_Printf(f, s);
    if (f[0] == '%' && f[1] == 'u') return gpg::STR_Printf(f, v, s, 'q');
    return gpg::STR_Printf(f, v, s);
}

static std::vector<std::string> S_tokens(const char* t, const char* d) { std::vector<std::string> v; gpg::STR_GetTokens(t, d, &v); return v; }
static std::string S_token1(const char* t, const char* d, int* ok, int* at) {
    std::string tok("zz"); const char* cur = t;
    *ok = gpg::STR_GetToken(&cur, d, &tok); *at = cur ? static_cast<int>(cur - t) : -1;
    return tok;
}
static std::string S_replace(const char* t, const char* f, const char* r, int* n) { std::string s(t); *n = gpg::STR_Replace(&s, f, r); return s; }
static std::string S_seps() { return gpg::STR_GetWordSeparators(); }
static int S_prev(const char* t, int i) { return gpg::STR_PrevWord(std::string(t), i); }
static int S_next(const char* t, int i) { return gpg::STR_NextWord(std::string(t), i); }

#include "gpgstr_script.inc"

int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 20000); }
