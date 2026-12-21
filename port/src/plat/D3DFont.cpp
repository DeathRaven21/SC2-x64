#include "../moho/D3DFont.h"
#include "../moho/DxtBlock.h"
#include "gpg/Str.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace Moho {

CD3DFont::Ptr CD3DFont::Get(int height, const char* face) {
    static Cache cache;
    return cache.Get(height, face);
}

CD3DFont::Ptr CD3DFont::Cache::Get(int height, const char* face) {
    auto key = std::make_pair(height, std::string(face));
    auto found = mEntries.find(key);
    if (found != mEntries.end()) return found->second;
    Ptr font(new CD3DFont(height, face, mCalls));
    if (!font->mGDI.font) font.reset();
    mEntries.emplace(std::move(key), font); // cache CreateFont failures too
    return font;
}

CD3DFont::Resources::~Resources() {
    // Deleting a selected GDI object can fail. Drop the memory DC first.
    if (dc) calls.deleteDC(dc);
    if (font) calls.deleteObject(font);
    if (bitmap) calls.deleteObject(bitmap);
}

CD3DFont::CD3DFont(int height, const char* face, FontGDI calls) : mGDI{calls} {
    mGDI.font = calls.createFont(int(0u - uint32_t(height)), 0, 0, 0, FW_DONTCARE,
        FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH, face);
    if (!mGDI.font) return;
    mPages.resize(256);
    auto dc = mGDI.dc = calls.createDC(nullptr);
    if (!dc) return;
    mGDI.bitmap = calls.createBitmap(128, 128, 1, 32, nullptr);
    calls.select(dc, mGDI.bitmap);
    calls.select(dc, mGDI.font);

    TEXTMETRICW tm{};
    calls.metrics(dc, &tm);
    mMetrics = {bool(tm.tmPitchAndFamily & TMPF_TRUETYPE), float(tm.tmHeight),
                float(tm.tmAscent), float(tm.tmDescent), float(tm.tmInternalLeading),
                float(tm.tmExternalLeading), float(tm.tmAveCharWidth), float(tm.tmOverhang)};

    const DWORD count = calls.kerning(dc, 0, nullptr);
    if (!count) return;
    std::vector<KERNINGPAIR> pairs(count);
    calls.kerning(dc, count, pairs.data());
    mKerning.reserve(count);
    for (const auto& k : pairs) mKerning.push_back({k.wFirst, k.wSecond, float(k.iKernAmount)});
    // The high word is compared first by the original sort.
    std::sort(mKerning.begin(), mKerning.end(), [](const FontKerning& a, const FontKerning& b) {
        return a.second != b.second ? a.second < b.second : a.first < b.first;
    });
}

const FontGlyph& CD3DFont::Glyph(wchar_t code) {
    auto& page = mPages[uint16_t(code) >> 8];
    if (page.empty()) page.resize(256);
    auto& glyph = page[uint16_t(code) & 255];
    auto dc = mGDI.dc;
    if (glyph.texture || !dc) return glyph;
    const auto& calls = mGDI.calls;

    calls.align(dc, TA_BASELINE);
    const int baseline = CeilToInt(mMetrics.ascent + 1.f);
    const int descent = CeilToInt(mMetrics.descent);
    RECT rect{};
    calls.draw(dc, &code, 1, &rect, DT_SINGLELINE | DT_NOPREFIX | DT_CALCRECT);
    const float advance = float(rect.right - rect.left);
    const int offset = int(mMetrics.averageWidth);
    const int w = (std::min)(128, (int(advance + mMetrics.averageWidth * 2.f) + 3) & ~3);
    const int h = (std::min)(128, (baseline + descent + 4) & ~3);
    rect = {0, 0, w + 4, h + 4};
    calls.fill(dc, &rect, static_cast<HBRUSH>(calls.stock(BLACK_BRUSH)));
    calls.background(dc, 0);
    calls.foreground(dc, 0xffffff);
    rect = {offset, baseline, offset, baseline};
    calls.draw(dc, &code, 1, &rect, DT_SINGLELINE | DT_NOPREFIX | DT_NOCLIP);

    // The x86 scratch image uses a 128-pixel stride but scans up to four
    // extra rows/columns. Reserve the tail, retaining the original stride.
    std::array<COLORREF, 128 * 132 + 4> pixels;
    for (int y = 0; y < h + 4; ++y)
        for (int x = 0; x < w + 4; ++x)
            pixels[128 * y + x] = calls.pixel(dc, x, y);

    auto blankColumn = [&](int x) {
        for (int y = 0; y < h; ++y) if (pixels[128 * y + x]) return false;
        return true;
    };
    int left = 0, right = w;
    while (right > 1 && blankColumn(right - 2)) --right;
    while (left + 1 < right && blankColumn(left + 1)) ++left;
    const int width = (right - left + 3) & ~3;
    right = left + width;

    auto blankRow = [&](int y) {
        for (int x = left; x < right; ++x) if (pixels[128 * y + x]) return false;
        return true;
    };
    int top = 0, bottom = h;
    while (bottom > 1 && blankRow(bottom - 2)) --bottom;
    while (top + 1 < bottom && blankRow(top + 1)) ++top;
    const int height = (bottom - top + 3) & ~3;
    bottom = top + height;

    std::vector<uint64_t> blocks;
    blocks.reserve((width / 4) * (height / 4) * 2);
    for (int y = top; y < bottom; y += 4) {
        for (int x = left; x < right; x += 4) {
            auto* src = reinterpret_cast<const unsigned char*>(pixels.data() + y * 128 + x);
            blocks.push_back(EncodeAlphaBlock(src));
            blocks.push_back(0xffff); // DXT5 white, palette index 0 for all pixels
        }
    }
    glyph.texture = CD3DRawBatchTexture::Create(width, height, blocks.data());
    glyph.left = float(left - offset);
    glyph.bottom = float(baseline - bottom);
    glyph.right = float(right - offset);
    glyph.top = float(baseline - top);
    glyph.advance = advance;
    return glyph;
}

void FontGlyph::Draw(IGlyphRenderer& target, gpg::Vector3 origin, gpg::Vector3 x, gpg::Vector3 y,
                     uint32_t color) const {
    const auto l = x * left, r = x * right, t = y * top, b = y * bottom;
    target.SetTexture(texture);
    target.DrawQuad({origin + l + b, color, {0, 1}}, {origin + r + b, color, {1, 1}},
                    {origin + r + t, color, {1, 0}}, {origin + l + t, color, {0, 0}});
}

gpg::Vector3 CD3DFont::Draw(const char* text, IGlyphRenderer& target, gpg::Vector3 origin,
                           gpg::Vector3 x, gpg::Vector3 y, uint32_t color, float limit) {
    float width = 0;
    wchar_t code;
    for (;;) {
        text = gpg::STR_DecodeUtf8Char(text, &code);
        if (!code) break;
        auto& glyph = Glyph(code);
        width += glyph.advance;
        if (std::isfinite(limit) && width > limit) break;
        glyph.Draw(target, origin, x, y, color);
        origin = origin + x * glyph.advance;
    }
    return origin;
}

void CD3DFont::Draw(const char* text, IGlyphRenderer& target, TextureUV point, uint32_t color) {
    Draw(text, target, {point.u, point.v, 0}, {1, 0, 0}, {0, -1, 0}, color,
         std::numeric_limits<float>::quiet_NaN());
}

float CD3DFont::Width(const char* text) {
    float width = 0;
    wchar_t code;
    for (;;) {
        text = gpg::STR_DecodeUtf8Char(text, &code);
        if (!code) return width;
        width += Glyph(code).advance;
    }
}

int CD3DFont::Fit(const char* text, float limit) {
    float width = 0;
    int count = 0;
    wchar_t code;
    for (;;) {
        text = gpg::STR_DecodeUtf8Char(text, &code);
        if (!code) break;
        width += Glyph(code).advance;
        if (width > limit) break;
        ++count;
    }
    return count;
}

} // namespace Moho
