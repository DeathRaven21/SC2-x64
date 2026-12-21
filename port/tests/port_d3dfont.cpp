#include "../src/moho/D3DFont.h"
#include "d3dfont_fixture.h"

using namespace Moho;
using Ptr = CD3DFont::Ptr;

static std::unique_ptr<CD3DFont::Cache> cache;
static void Setup() {
    FontGDI calls;
    calls.createFont = MakeFont;
    calls.createDC = MemoryDC;
    calls.createBitmap = Bitmap;
    calls.draw = Draw;
    calls.deleteDC = DropDC;
    calls.deleteObject = DropObject;
    cache = std::make_unique<CD3DFont::Cache>(calls);
}
static void Teardown() { cache.reset(); }
static Ptr Get(int height, const char* name) { return cache->Get(height, name); }
static bool Same(const Ptr& a, const Ptr& b) { return a.get() == b.get(); }
static unsigned Refs(const Ptr& ptr) { return ptr->mRefCount; }
static void Drop(Ptr& ptr) { ptr.reset(); }
static unsigned Entries() { return unsigned(cache->Size()); }
static void Metrics(const Ptr& font) {
    const auto& m = font->Metrics();
    std::printf("tm%d ", m.trueType);
    float fields[]{m.height, m.ascent, m.descent, m.internalLeading, m.externalLeading, m.averageWidth, m.overhang};
    floats::Print(fields);
    Dump(font->Kerning().data(), font->Kerning().size() * sizeof(FontKerning));
}
struct Target final : IGlyphRenderer {
    void SetTexture(const std::shared_ptr<CD3DBatchTexture>& ref) override {
        const auto& tex = static_cast<CD3DRawBatchTexture&>(*ref);
        EmitTexture(tex.width, tex.height, tex.data->bytes.data(), tex.data->bytes.size());
    }
    void DrawQuad(const TextureVertex& a, const TextureVertex& b,
                  const TextureVertex& c, const TextureVertex& d) override {
        floats::Print(a);
        floats::Print(b);
        floats::Print(c);
        floats::Print(d);
    }
} target;
static void Glyph(const Ptr& font, wchar_t code) {
    const auto& g = font->Glyph(code);
    auto copy = g.texture;
    std::printf("owners%u ", unsigned(copy.use_count()));
    target.SetTexture(copy);
    float values[]{g.left, g.bottom, g.right, g.top, g.advance};
    floats::Print(values);
    floats::Print(g.reserved);
}
static void VectorOps(const Params& p, U i, float sample) {
    const TextureUV uv{p.position[0], p.position[1]};
    TextureUV pair = uv;
    floats::Print(pair);
    const gpg::Vector3 a{p.x[0], p.x[1], p.x[2]}, b{p.y[0], p.y[1], p.y[2]};
    gpg::Vector3 v = a;
    floats::Print(v);
    v = b;
    floats::Print(v);
    floats::Print(b + a);
    v = a + v;
    floats::Print(v);
    floats::Print(v * p.position[2]);
    floats::Print(v[i % 3]);
    Check(&(v += i % 2 ? v : b) == &v);
    floats::Print(v);
    for (float n : {sample, p.limit, p.x[0]}) floats::Print(CeilToInt(n));
}
static void Text(const Ptr& font, const char* text, const Params& p) {
    const auto width = font->Width(text);
    floats::Print(width);
    const auto fit = font->Fit(text, p.limit), exact = font->Fit(text, width);
    std::printf("fit%d/%d ", fit, exact);
    auto vec = [](const float* v) { return gpg::Vector3{v[0], v[1], v[2]}; };
    const auto pen = font->Draw(text, target, vec(p.position), vec(p.x), vec(p.y), p.color, p.limit);
    floats::Print(pen);
    font->Draw(text, target, {p.position[0], p.position[1]}, p.color);
}

#include "d3dfont_script.inc"
int main(int argc, char** argv) {
    const int result = Run(argc > 1 ? std::atoi(argv[1]) : 128);
    // A font can survive cache reset. Oversized fonts need the extra
    // scratch rows. Do not exercise that out-of-bounds x86 case.
    CD3DFont::Cache fonts;
    auto large = fonts.Get(146, "Arial");
    fonts.Clear();
    Check(large && large->mRefCount == 1);
    auto& glyph = large->Glyph(L'W');
    Check(glyph.texture && glyph.texture->width <= 128 && glyph.texture->height <= 128);
    return result;
}
