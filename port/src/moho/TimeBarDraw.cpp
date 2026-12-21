#include "TimeBarDraw.h"
#include "BatchCache.h"
#include "D3DFont.h"
#include "GameTime.h"
#include "PrimBatcher.h"
#include "TimeBar.h"
#include "gpg/CStringLess.h"
#include <limits>
#include <map>

namespace Moho {
namespace {
struct BatchRenderer final : TimeBarRenderer {
    PrimBatcher& batch;
    CD3DFont::Ptr font;
    explicit BatchRenderer(PrimBatcher& b) : batch(b) {}
    void Solid(uint32_t color) override {
        batch.SetTexture(BatchTextureCache::Get().Solid(color));
    }
    void Quad(const TextureVertex& a,const TextureVertex& b,
              const TextureVertex& c,const TextureVertex& d) override {
        batch.DrawQuad(a,b,c,d);
    }
    void Line(const TextureVertex& a,const TextureVertex& b) override { batch.DrawLine(a,b); }
    Metrics Font(int size,const char* name) override {
        font=CD3DFont::Get(size,name);
        const auto& metrics=font->Metrics();
        return {metrics.height,metrics.ascent,metrics.externalLeading};
    }
    float Width(const char* text) override { return font->Width(text); }
    void Text(const char* text,gpg::Vector3 p,gpg::Vector3 u,gpg::Vector3 v,
              uint32_t color,float limit) override {
        font->Draw(text,batch,p,u,v,color,limit);
    }
};

TextureVertex Vertex(float x,float y,uint32_t color=0xffffffffu) {
    return {{x,y,0},color,{0,0}};
}
} // namespace

void DrawTimeBar(PrimBatcher& batch,float x,float y,float width,float height,float seconds) {
    BatchRenderer renderer(batch);
    DrawTimeBar(renderer,x,y,width,height,seconds);
}

void DrawTimeBar(TimeBarRenderer& renderer,float x,float y,float width,float height,float seconds) {
    constexpr uint32_t white=0xffffffffu,bg=0x80000000u;
    renderer.Solid(white);
    const float right=x+width,bottom=y+height;
    renderer.Quad(Vertex(x,y,bg),Vertex(x,bottom,bg),Vertex(right,bottom,bg),Vertex(right,y,bg));
    const auto font=renderer.Font(10,"Times New Roman");

    gpg::fastvector_n<TimeBarEntry,1000> samples;
    TimeBar::Get().Snapshot(samples,seconds);
    // Snapshot is newest first. Keep that spelling when two labels differ only by case.
    std::map<const char*,float,gpg::CStringLessNoCase> labels;
    for (const auto& e : samples) labels.try_emplace(e.name,0.f);
    float nextY=font.ascent+y+1.f,labelWidth=0;
    for (auto& [name,baseline] : labels) {
        baseline=nextY;
        nextY=(font.externalLeading+font.height)+baseline;
        float size=renderer.Width(name)+2.f;
        if (size>labelWidth) labelWidth=size;
    }
    const float left=x+labelWidth;
    constexpr auto unlimited=std::numeric_limits<float>::quiet_NaN();          // 0x1066e40
    for (auto& [name,baseline] : labels) {
        renderer.Text(name,{left-renderer.Width(name),baseline,0},
                      {1,0,0},{0,-1,0},white,unlimited);
    }
    renderer.Solid(white);
    renderer.Line(Vertex(x,y),Vertex(right,y));
    renderer.Line(Vertex(right,y),Vertex(right,bottom));
    renderer.Line(Vertex(right,bottom),Vertex(x,bottom));
    renderer.Line(Vertex(x,bottom),Vertex(x,y));

    const int64_t now=GameTicks();
    if (!gpg::time::gFrequency) gpg::time::TicksToMilliseconds(0);
    const double ticks=double(gpg::time::gFrequency)*seconds;
    const int64_t duration=(ticks>=-0x1p63 && ticks<0x1p63) ? int64_t(ticks) : INT64_MIN;
    // 0x51a550 stores a float scale but retains the x87 quotient for the offset.
    const double quotient=(double(width)-labelWidth)/double(duration);
    const float scale=float(quotient),offset=float(double(right)-double(now)*quotient);
    for (const auto& e : samples) {
        const float baseline=labels.find(e.name)->second;
        const double begin=double(e.start)*scale+offset,end=double(e.end)*scale+offset;
        float a=(begin<right-1.f) ? float(begin) : right-1.f;
        if (left>a) a=left;
        float b=(end<right) ? float(end) : right;
        if (a+1.f>b) b=a+1.f;
        renderer.Line(Vertex(a,baseline,e.color),Vertex(b,baseline,e.color));
    }
}
} // namespace Moho
