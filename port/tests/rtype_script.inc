// Differential test script for the gpg reflection core (exe 0xb5c170 .. 0xb5cc70): registry, by-name map, type
// list, fields, bases, IsDerivedFrom, upcast. The including file provides the T_ adapters; types are handles 0..N-1.
// The built-in RType and RObject types are present on both sides (what RObject::GetClass of a type returns); they
// print as -1.
// Not covered: RTYPE_InitAll (0xb5c500 builds a std::stringstream first, which needs C runtime start-up state).
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>

static uint32_t g_rng = 0x7a11c0deu;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static uint32_t Rn(uint32_t n) { return n ? Rnd() % n : 0; }

enum { kTypes = 20 };
static const char* const kTypeNames[] = {"Alpha", "Beta", "Gamma", "Delta", "Unit", "Entity", "Prop", "Weapon", "int", "float", "Alpha2", "Be", "Z", ""};
static const char* const kFieldNames[] = {"mA", "mB", "mC", "Health", "Armor", "x", "y", "z", "mArmy", "Name", "mAa", "m"};

static void Dump(int t) {
    printf(" T%d{b", t);
    for (int k = 0; k < T_nBases(t); k++) { int ty, off, v; T_base(t, k, &ty, &off, &v); printf(" %d+%d", ty, off); }
    printf(" f");
    for (int k = 0; k < T_nFields(t); k++) { int ty, off, v; const char* n = T_fieldAt(t, k, &ty, &off, &v); printf(" %s:%d+%d/%d", n, ty, off, v); }
    printf("}");
}

static int RunScript(int cases) {
    for (int i = 0; i < kTypes; i++) T_new(i, kTypeNames[i == 0 ? 0 : Rn(14)]);
    T_registerSelf(0);
    for (int id = 0; id < cases; id++) {
        printf("case %d", id);
        int t = static_cast<int>(Rn(kTypes)), u = static_cast<int>(Rn(kTypes));
        switch (Rn(12)) {
        case 0: T_register(t); printf(" reg %d", t); break;
        case 1: { int r = T_lookup(t); printf(" look %d=%d inits=%d flags=%d", t, r, T_inits(t), T_flags(t)); } break;
        case 2: if (T_nFields(t) < 30) { const char* n = kFieldNames[Rn(12)]; int off = static_cast<int>(Rn(64)) * 4, v = static_cast<int>(Rn(4));
                    T_addField(t, n, u, off, v); printf(" field %d %s", t, n); Dump(t); } break;
        case 3: T_finish(t); printf(" finish"); Dump(t); break;
        case 4: if (u < t && T_nBases(t) < 3 && T_nFields(t) + T_nFields(u) <= 30) { int off = static_cast<int>(Rn(8)) * 8;
                    T_addBase(t, u, off); printf(" base %d<-%d+%d", t, u, off); Dump(t); } break;
        case 5: { const char* n = kFieldNames[Rn(12)]; int off = -1; int k = T_field(t, n, &off); printf(" get %d.%s=%d@%d", t, n, k, off); } break;
        case 6: { int off = 12345; int a = T_derived(t, u, &off); int b = T_derived(t, u, nullptr); printf(" derived %d,%d=%d/%d off=%d", t, u, a, b, off); } break;
        case 7: { int objOff = Rn(4) ? static_cast<int>(Rn(16)) * 4 : -1, ty = -2; int r = T_upcast(t, objOff, u, &ty); printf(" up %d@%d->%d = %d type %d", t, objOff, u, r, ty); } break;
        case 8: { const char* n = Rn(8) ? kTypeNames[Rn(14)] : nullptr; printf(" named(%s)=%d count=%d", n ? n : "<null>", T_byName(n), T_namedCount()); } break;
        case 9: { int n = T_listCount(); printf(" list %d:", n); for (int k = 0; k < n; k++) printf(" %d", T_at(k)); } break;
        case 10: { std::string s = T_lexical(t); size_t p = s.find(" at 0x"); printf(" lex %d [%s] set=%d", t, s.substr(0, p == std::string::npos ? s.size() : p + 6).c_str(), T_setLexical(t)); } break;
        default: { int ty = -2; int same = T_selfRef(t, &ty); printf(" self %d same=%d type=%d nulls=%d", t, same, ty, T_nullSlots(t)); } break;
        }
        printf("\n");
    }
    printf("done %d cases\n", cases);
    return 0;
}
