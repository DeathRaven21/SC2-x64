#include "bvser.h"
#include "batchtex.h"
#include "../d3dfont_fixture.h"

using namespace batch32;
struct Font {
    U vt, refs, handle, spare, trueType;
    float metrics[7];
    U pages[4], proxy;
    unsigned char *first, *last, *end;
    U dc, bitmap;
};
static_assert(sizeof(Font) == 0x58);
using Ptr = Font*;

static void __stdcall SelectTexture(const Shared<Raw>* texture) {
    auto& tex = *texture->ptr;
    auto& data = *tex.data.ptr;
    EmitTexture(tex.width, tex.height, data.first, data.last - data.first);
}
struct Vertex { U words[6]; };
static void __stdcall Quad(Vertex* a, Vertex* b, Vertex* c, Vertex* d) {
    floats::Print(*a);
    floats::Print(*b);
    floats::Print(*c);
    floats::Print(*d);
}

// The original deletes two selected objects, then deletes the DC with
// DeleteObject. Capture its order, then release the real handles safely.
static BOOL WINAPI Cleanup(HGDIOBJ obj) {
    static unsigned phase = 0;
    static HGDIOBJ handles[2]{};
    if (phase < 2) {
        Check(GetObjectType(obj) == (phase ? OBJ_BITMAP : OBJ_FONT));
        handles[phase++] = obj;
    } else {
        Check(GetObjectType(obj) == OBJ_MEMDC);
        DropDC(static_cast<HDC>(obj));
        DropObject(handles[0]);
        DropObject(handles[1]);
        phase = 0;
    }
    return TRUE;
}

static void Setup() {
    bvser32::Redirect();
    SetImport(0x10c51e0, reinterpret_cast<void*>(MakeFont));
    SetImport(0x10c51e4, reinterpret_cast<void*>(MemoryDC));
    SetImport(0x10c51e8, reinterpret_cast<void*>(Bitmap));
    SetImport(0x10c51ec, reinterpret_cast<void*>(SelectObject));
    SetImport(0x10c51f0, reinterpret_cast<void*>(GetTextMetricsW));
    SetImport(0x10c51f4, reinterpret_cast<void*>(GetKerningPairsW));
    SetImport(0x10c51f8, reinterpret_cast<void*>(Cleanup));
    SetImport(0x10c51fc, reinterpret_cast<void*>(SetTextAlign));
    SetImport(0x10c5200, reinterpret_cast<void*>(GetStockObject));
    SetImport(0x10c5204, reinterpret_cast<void*>(SetBkColor));
    SetImport(0x10c5208, reinterpret_cast<void*>(SetTextColor));
    SetImport(0x10c520c, reinterpret_cast<void*>(GetPixel));
    SetImport(0x10c58e4, reinterpret_cast<void*>(FillRect));
    SetImport(0x10c58e8, reinterpret_cast<void*>(Draw));
    HookJump(0x43a9d0, reinterpret_cast<void*>(SelectTexture));
    HookJump(0x43aff0, reinterpret_cast<void*>(Quad));
    Call(0x1063860);
    Call(0x10638a0);
}
static void Teardown() { Call(0x1099760); }
static Ptr Get(int height, const char* name) {
    Ptr out = nullptr;
    Call(0x429430, {0, U(height)}, {P(&out), P(name)});
    return out;
}
static bool Same(Ptr a, Ptr b) { return a == b; }
static unsigned Refs(Ptr ptr) { return ptr->refs; }
static void Drop(Ptr& ptr) { Call(0x42aaf0, {0, 0, 0, 0, P(&ptr)}); Check(!ptr); }
static unsigned Entries() { return bvser32::Word(0x18ccae0); }
static void Metrics(Ptr font) {
    std::printf("tm%d ", int(font->trueType & 255));
    floats::Print(font->metrics);
    Dump(font->first, font->first ? font->last - font->first : 0);
}
struct GlyphData {
    Shared<Raw> texture;
    float metrics[5];
    U reserved[2];
};
static void Glyph(Ptr font, wchar_t code) {
    auto* g = reinterpret_cast<GlyphData*>(Call(0x429ab0, {}, {P(font), U(code)}));
    Shared<Raw> copy{};
    if (code & 1) Call(0x42a140, {P(&g->texture), 0, 0, 0, P(&copy)});
    else Call(0x42ebb0, {P(&copy), P(&g->texture)});
    std::printf("owners%u ", copy.control->strong);
    SelectTexture(&copy);
    floats::Print(g->metrics);
    floats::Print(g->reserved);
    Call(0x42ecd0, {P(&copy)});
}
static void VectorOps(const Params& p, U i, float sample) {
    float uv[2], pair[2], a[3], b[3], v[3], temp[3];
    Check(Call(0x42ed30, {0, P(uv)}) == P(uv));
    Call(0x42ec40, {0, P(uv)}, {floats::Bits(p.position[0]), floats::Bits(p.position[1])});
    Call(0x42ed40, {0, P(pair)}, {P(uv)});
    floats::Print(pair);
    auto init = [](float* out, const float* in) {
        Call(0x42ec60, {0, P(out)}, {floats::Bits(in[0]), floats::Bits(in[1]), floats::Bits(in[2])});
    };
    init(a, p.x);
    init(b, p.y);
    Check(Call(0x42ceb0, {0, P(v)}) == P(v));
    Call(0x42ebe0, {0, P(v)}, {P(a)});
    floats::Print(v);
    Call(0x42ed60, {0, P(v)}, {P(b)});
    floats::Print(v);
    Call(0x42ec00, {0, P(a)}, {P(temp), P(b)});
    floats::Print(temp);
    Call(0x42ce70, {0, P(v)}, {P(a)});
    floats::Print(v);
    Call(0x42ec90, {0, P(v)}, {P(temp), floats::Bits(p.position[2])});
    floats::Print(temp);
    floats::Print(float(CallF(0x42cec0, {0, P(v)}, {i % 3})));
    Check(Call(0x7aefc0, {P(v), P(i % 2 ? v : b)}) == P(v));
    floats::Print(v);
    for (float n : {sample, p.limit, p.x[0]}) floats::Print(Call(0x42ed10, {}, {floats::Bits(n)}));
}
static void Text(Ptr font, const char* text, const Params& p) {
    U width = CallSSE(0x42a660, {0, 0, 0, 0, 0, P(font)}, {P(text)});
    floats::Print(width);
    int fit = Call(0x42a6d0, {}, {P(font), P(text), floats::Bits(p.limit)});
    int exact = Call(0x42a6d0, {}, {P(font), P(text), width});
    std::printf("fit%d/%d ", fit, exact);
    float pen[3]{};
    Call(0x42a4b0, {P(p.position), 0, 0, 0, 0, P(pen)},
         {P(font), P(text), 0x123456, P(p.x), P(p.y), p.color, floats::Bits(p.limit)});
    floats::Print(pen);
    Call(0x42a5c0, {P(p.position)}, {P(font), P(text), 0x123456, p.color});
}

#include "../d3dfont_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 128);
}
