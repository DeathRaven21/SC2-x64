// port64_rtype.exe: runs tests/rtype_script.inc against the 64-bit port of the gpg reflection core.
#include "gpg/RType.h"
#include <cstdlib>
#include <string>
#include <vector>

struct TestType : gpg::RType {
    const char* mName = ""; int mInits = 0;
    const char* GetName() const override { return mName; }
    void Init() override { mInits++; }
};
template <int N> struct Tag {};
static const std::type_info* const kInfos[20] = {
    &typeid(Tag<0>), &typeid(Tag<1>), &typeid(Tag<2>), &typeid(Tag<3>), &typeid(Tag<4>), &typeid(Tag<5>), &typeid(Tag<6>), &typeid(Tag<7>), &typeid(Tag<8>), &typeid(Tag<9>),
    &typeid(Tag<10>), &typeid(Tag<11>), &typeid(Tag<12>), &typeid(Tag<13>), &typeid(Tag<14>), &typeid(Tag<15>), &typeid(Tag<16>), &typeid(Tag<17>), &typeid(Tag<18>), &typeid(Tag<19>)};
static TestType* g_types[20];
static int g_count = 0;
static std::vector<gpg::RType*> g_listed;                 // what T_at needs to know how many entries exist
static char g_object[4096];

static int Index(const gpg::RType* t) { for (int i = 0; i < g_count; i++) if (g_types[i] == t) return i; return -1; }
static void T_new(int i, const char* name) { g_types[i] = new TestType; g_types[i]->mName = name; if (i >= g_count) g_count = i + 1; }
static void T_registerSelf(int) {}                          // the built-in RType type is registered by the library
static void T_register(int i) { gpg::RTYPE_Register(kInfos[i], g_types[i]); }
static int T_lookup(int i) { return Index(gpg::RTYPE_Lookup(kInfos[i])); }
static int T_inits(int i) { return g_types[i]->mInits; }
static int T_flags(int i) { return (g_types[i]->mInitStarted ? 1 : 0) | (g_types[i]->mInitFinished ? 2 : 0); }
static void T_addField(int i, const char* name, int type, int offset, int v) { gpg::RField f; f.mName = name; f.mType = g_types[type]; f.mOffset = offset; f.mV = v; g_types[i]->mFields.push_back(f); }
static void T_finish(int i) { g_types[i]->Finish(); }
static void T_addBase(int i, int base, int offset) { gpg::RField b; b.mType = g_types[base]; b.mOffset = offset; g_types[i]->AddBase(b); }
static int T_nBases(int i) { return static_cast<int>(g_types[i]->mBases.size()); }
static int T_nFields(int i) { return static_cast<int>(g_types[i]->mFields.size()); }
static void T_base(int i, int k, int* type, int* offset, int* v) { const gpg::RField& f = g_types[i]->mBases[k]; *type = Index(f.mType); *offset = f.mOffset; *v = f.mV; }
static const char* T_fieldAt(int i, int k, int* type, int* offset, int* v) { const gpg::RField& f = g_types[i]->mFields[k]; *type = Index(f.mType); *offset = f.mOffset; *v = f.mV; return f.mName; }
static int T_field(int i, const char* name, int* offset) {
    const gpg::RField* f = g_types[i]->GetFieldNamed(name); if (!f) return -1;
    *offset = f->mOffset; return static_cast<int>(f - g_types[i]->mFields.data());
}
static int T_derived(int i, int j, int* offset) { return g_types[i]->IsDerivedFrom(g_types[j], offset); }
static int T_upcast(int i, int objOff, int j, int* outType) {
    gpg::RRef src; src.mObj = objOff < 0 ? nullptr : g_object + objOff; src.mType = g_types[i];
    gpg::RRef r = gpg::REF_UpcastStatic(src, g_types[j]);
    *outType = Index(r.mType); return r.mObj ? static_cast<int>(static_cast<char*>(r.mObj) - g_object) : -1;
}
static int T_byName(const char* name) { return Index(gpg::RTYPE_FindNamed(name)); }
static int T_namedCount() { return gpg::RTYPE_NamedCount(); }
static int T_listCount() { return static_cast<int>(gpg::RTYPE_GetList().size()); }
static int T_at(int k) { return Index(gpg::RTYPE_At(k)); }
static std::string T_lexical(int i) { gpg::RRef r; r.mObj = g_object; r.mType = g_types[i]; return g_types[i]->GetLexical(r); }
static int T_setLexical(int i) { gpg::RRef r; return g_types[i]->SetLexical(r, "x"); }
static int T_selfRef(int i, int* type) { gpg::RRef r = g_types[i]->GetDerivedObjectRef(); *type = Index(r.mType); return r.mObj == g_types[i]; }
static int T_nullSlots(int i) { return (g_types[i]->IsIndexed() ? 1 : 0) | (g_types[i]->IsPointer() ? 2 : 0) | (g_types[i]->IsEnumType() ? 4 : 0); }

#include "rtype_script.inc"

int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 20000); }
