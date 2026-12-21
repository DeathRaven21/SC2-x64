#pragma once
#include "CountedObject.h"
#include "GlyphRenderer.h"
#include <map>
#include <string>
#include <utility>
#include <vector>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace Moho {

// Calls are copied into the font, so a live handle can outlast its cache.
struct FontGDI {
    decltype(&CreateFontA) createFont = CreateFontA;
    decltype(&CreateCompatibleDC) createDC = CreateCompatibleDC;
    decltype(&CreateBitmap) createBitmap = CreateBitmap;
    decltype(&SelectObject) select = SelectObject;
    decltype(&GetTextMetricsW) metrics = GetTextMetricsW;
    decltype(&GetKerningPairsW) kerning = GetKerningPairsW;
    decltype(&DeleteObject) deleteObject = DeleteObject;
    decltype(&DeleteDC) deleteDC = DeleteDC;
    decltype(&SetTextAlign) align = SetTextAlign;
    decltype(&DrawTextW) draw = DrawTextW;
    decltype(&GetStockObject) stock = GetStockObject;
    decltype(&FillRect) fill = FillRect;
    decltype(&SetBkColor) background = SetBkColor;
    decltype(&SetTextColor) foreground = SetTextColor;
    decltype(&GetPixel) pixel = GetPixel;
};

struct FontMetrics {
    bool trueType = false;
    float height = 0, ascent = 0, descent = 0;
    float internalLeading = 0, externalLeading = 0, averageWidth = 0, overhang = 0;
};

struct FontKerning {
    uint16_t first, second;
    float amount;
};

struct FontGlyph {
    std::shared_ptr<CD3DBatchTexture> texture;
    float left = 0, bottom = 0, right = 0, top = 0, advance = 0;
    uint32_t reserved[2]{};
    void Draw(IGlyphRenderer&, gpg::Vector3 origin, gpg::Vector3 x, gpg::Vector3 y,
              uint32_t color) const;                                         // 0x42a1a0
};

class CD3DFont final : public CountedObject {
public:
    using Ptr = CountedPtr<CD3DFont>;
    class Cache {
    public:
        explicit Cache(FontGDI calls = {}) : mCalls(calls) {}
        Ptr Get(int height, const char* face);                                // 0x429430
        void Clear() { mEntries.clear(); }
        std::size_t Size() const { return mEntries.size(); }
    private:
        FontGDI mCalls;
        std::map<std::pair<int, std::string>, Ptr> mEntries;
    };

    static Ptr Get(int height, const char* face);
    CD3DFont(const CD3DFont&) = delete;
    CD3DFont& operator=(const CD3DFont&) = delete;
    ~CD3DFont() override = default;                                           // 0x4299b0, 0x4299d0
    const FontMetrics& Metrics() const { return mMetrics; }
    const std::vector<FontKerning>& Kerning() const { return mKerning; }
    const FontGlyph& Glyph(wchar_t code);                                    // 0x429ab0
    gpg::Vector3 Draw(const char* text, IGlyphRenderer&, gpg::Vector3 origin,
                      gpg::Vector3 x, gpg::Vector3 y, uint32_t color, float limit); // 0x42a4b0
    void Draw(const char* text, IGlyphRenderer&, TextureUV point, uint32_t color); // 0x42a5c0
    float Width(const char* text);                                           // 0x42a660
    int Fit(const char* text, float limit);                                   // 0x42a6d0

private:
    CD3DFont(int height, const char* face, FontGDI calls);                    // 0x429690
    FontMetrics mMetrics;
    std::vector<std::vector<FontGlyph>> mPages;
    std::vector<FontKerning> mKerning;
    struct Resources {
        FontGDI calls;
        HFONT font = nullptr;
        HDC dc = nullptr;
        HBITMAP bitmap = nullptr;
        ~Resources();
    } mGDI;
};

} // namespace Moho
