#pragma once
#include "MauiControl.h"

namespace Moho {
struct MauiHistogramSeries {                                                    // 20 bytes on x86
    MauiHistogramSeries()=default;
    MauiHistogramSeries(const MauiHistogramSeries&);
    MauiHistogramSeries& operator=(const MauiHistogramSeries&)=default;
    MauiHistogramSeries(MauiHistogramSeries&&) noexcept=default;
    MauiHistogramSeries& operator=(MauiHistogramSeries&&) noexcept=default;
    std::uint32_t color=0;
    std::vector<float> samples;
};
class CMauiHistogram final : public CMauiControl {
public:
    CMauiHistogram(const LuaObject& table,CMauiControl* parent=nullptr);       // 0x99b4c0
    static void RegisterReflection();
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;
    void Draw(PrimitiveBatch&,unsigned) override {}                            // 0x99b620
    void Dump() override;                                                      // 0x99b630

    void SetXIncrement(int value) { mXIncrement=value; }                       // 0x99b360
    void SetYIncrement(int value) { mYIncrement=value; }                       // 0x99b370
    void AddSeries(const MauiHistogramSeries&);                                // 0x99b5c0
    void InsertSeries(std::size_t index,const MauiHistogramSeries&);          // 0x99c220
    void EraseSeries(std::size_t first,std::size_t last);                     // 0x99c280
    void ClearSeries() { mSeries.clear(); }                                    // 0x99b5e0
    // The x86 constructor leaves these untouched. Nothing reads them before
    // a setter in the supplied build. Use deterministic native defaults.
    int mXIncrement=0,mYIncrement=0;
    std::vector<MauiHistogramSeries> mSeries;
};
void MAUI_RegisterHistogramMethods(lua_State*);
} // namespace Moho
