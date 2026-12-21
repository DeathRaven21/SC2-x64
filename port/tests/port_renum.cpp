// port64_renum.exe: runs tests/renum_script.inc against the 64-bit port of gpg::REnumType.
#include "gpg/Archive.h"
#include <cstdlib>
#include <string>

struct TestEnum : gpg::REnumType { const char* GetName() const override { return "TestEnum"; } };
static gpg::REnumType* g_enum;
static const char* E_token() {
    g_enum = static_cast<gpg::REnumType*>(gpg::RTYPE_Of<gpg::ArchiveToken>());
    if (!g_enum || g_enum->mSize != 4 || g_enum->mEnums.size() != 5) abort();
    return g_enum->GetName();
}
static void E_new(const char* prefix) { g_enum = new TestEnum; g_enum->mPrefix = prefix; }
static void E_add(const char* name, int value) { g_enum->AddEnum(name, value); }
static int E_set(const char* text, int* out) { gpg::RRef r; r.mObj = out; r.mType = g_enum; return g_enum->SetLexical(r, text); }
static const char* E_strip(const char* text) { return g_enum->StripPrefix(text); }
static int E_value(const char* name, int* out) { return g_enum->GetEnumValue(name, out); }
static std::string E_lexical(int value) { gpg::RRef r; r.mObj = &value; r.mType = g_enum; return g_enum->GetLexical(r); }
static int E_parse(const char* text, unsigned cut, int* out) { return gpg::STR_ParseNumber(text, text + cut, out); }

#include "renum_script.inc"

int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 20000); }
