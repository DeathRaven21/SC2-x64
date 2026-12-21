// port64_rprim.exe: runs tests/rprim_script.inc against the 64-bit port of the built-in gpg types.
#include "gpg/RType.h"
#include "gpg/MemBuffer.h"
#include <cstdlib>
#include <string>

static const std::type_info* const kInfos[17] = {&typeid(void), &typeid(char), &typeid(short), &typeid(int), &typeid(long), &typeid(signed char),
    &typeid(unsigned char), &typeid(unsigned short), &typeid(unsigned int), &typeid(unsigned long), &typeid(bool), &typeid(float),
    &typeid(std::string), &typeid(gpg::RType), &typeid(gpg::RObject), &typeid(gpg::MemBuffer<char>), &typeid(gpg::MemBuffer<const char>)};
static gpg::RType* T(int k) { return gpg::RTYPE_Lookup(kInfos[k]); }
static const char* B_name(int k) { return T(k)->GetName(); }
static int B_size(int k) { return T(k)->mSize; }
static int B_funcs(int k) { int m = 0; for (int i = 0; i < 6; i++) if (T(k)->mFuncs[i]) m |= 1 << i; return m; }
static int B_nBases(int k) { return static_cast<int>(T(k)->mBases.size()); }
static int B_set(int k, const char* text, unsigned char* out) { gpg::RRef r; r.mObj = out; r.mType = T(k); return T(k)->SetLexical(r, text); }
static std::string B_get(int k, const unsigned char* in) { gpg::RRef r; r.mObj = const_cast<unsigned char*>(in); r.mType = T(k); return T(k)->GetLexical(r); }
static std::string B_string(const char* text) { std::string s("old"); gpg::RRef r; r.mObj = &s; r.mType = T(12); T(12)->SetLexical(r, text); return T(12)->GetLexical(r); }

using Ref = gpg::RRef;
static Ref B_new(int k) {
    Ref result=T(k)->NewRef();
    if (result.mType!=T(k) || !result.mObj) std::abort();
    return result;
}
static void B_delete(const Ref& r) { r.Delete(); }
static Ref B_call(int k, int op, void* place = nullptr, Ref* src = nullptr) {
    auto fn = T(k)->mFuncs[op];
    Ref out{};
    switch (op) {
    case 0: reinterpret_cast<Ref* (*)(Ref*)>(fn)(&out); break;
    case 1: reinterpret_cast<Ref* (*)(Ref*, Ref*)>(fn)(&out, src); break;
    case 3: reinterpret_cast<Ref* (*)(Ref*, void*)>(fn)(&out, place); break;
    case 4: reinterpret_cast<Ref* (*)(Ref*, void*, Ref*)>(fn)(&out, place, src); break;
    default: reinterpret_cast<void (*)(void*)>(fn)(place); return {};
    }
    if (out.mType != T(k)) abort();
    return out;
}
static void* B_ptr(Ref r) { return r.mObj; }
#include "rprim_script.inc"

int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 20000); }
