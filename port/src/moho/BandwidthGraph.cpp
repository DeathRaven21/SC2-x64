#include "BandwidthGraph.h"
#include "BatchCache.h"
#include "ClientManager.h"
#include "D3DFont.h"
#include "PrimBatcher.h"
#include "SceneRender.h"
#include "gpg/Str.h"
#include <algorithm>
#include <cmath>

namespace Moho::draw {
namespace {
BandwidthGraph graph;
struct BatchCanvas final : BandwidthGraph::Canvas {
    PrimBatcher& batch;
    CD3DFont::Ptr font;
    explicit BatchCanvas(PrimBatcher& b) : batch(b) {}
    void Font(int height,const char* face) override { font=CD3DFont::Get(height,face); }
    float Ascent() const override { return font->Metrics().ascent; }
    float Descent() const override { return font->Metrics().descent; }
    float Width(const char* text) override { return font->Width(text); }
    void Text(const char* text,TextureUV p,unsigned color) override { font->Draw(text,batch,p,color); }
    void Solid(unsigned color) override { batch.SetTexture(BatchTextureCache::Get().Solid(color)); }
    void Quad(const TextureVertex& a,const TextureVertex& b,const TextureVertex& c,
              const TextureVertex& d) override { batch.DrawQuad(a,b,c,d); }
    void Line(const TextureVertex& a,const TextureVertex& b) override { batch.DrawLine(a,b); }
};
TextureVertex Vertex(float x,float y,unsigned color=~0u) {
    return {{x,y,0},color,{0,0}};
}
int FloorToInt(float x) {
    if (!(x>=-2147483648.f && x<2147483648.f)) return INT32_MIN;
    return int(std::floor(x));
}
} // namespace

void BandwidthGraph::Plot(Canvas& canvas,const std::vector<NetRate>& samples,int x,int bottom,
                          float scale,unsigned sent,unsigned received) {
    TextureVertex previousSent,previousReceived;
    for (unsigned i=0;i<samples.size();++i) {
        float left=float(i+unsigned(x));
        auto a=Vertex(left,float(bottom)-samples[i].sent*scale,sent);
        auto b=Vertex(left,float(bottom)-samples[i].received*scale,received);
        if (i) {
            canvas.Line(previousSent,a);
            canvas.Line(previousReceived,b);
        }
        previousSent=a;
        previousReceived=b;
    }
}

void BandwidthGraph::Draw(Canvas& canvas,IClientManager* clients,int x,int y,int width,int height) {
    if (!clients) return;
    auto connection=clients->Connector().lock();
    if (!connection) return;

    canvas.Font(10,"Courier New");
    int top=y+CeilToInt(canvas.Ascent())+1;
    int bottom=y+height-CeilToInt(canvas.Descent())-1;
    int plotHeight=bottom-top;
    int left=x+CeilToInt(canvas.Width("10000"))+2;
    int columns=x+width-left;
    float l=float(x),r=float(x+width),t=float(y),b=float(y+height);
    constexpr unsigned background=0x80000000;
    canvas.Solid(~0u);
    canvas.Quad(Vertex(l,t,background),Vertex(l,b,background),
                Vertex(r,b,background),Vertex(r,t,background));

    int milliseconds=FloorToInt(SceneRenderSettings::bandwidthDisplaySeconds*1000.f);
    float kernel=SceneRenderSettings::bandwidthDisplayKernel;
    auto window=uint64_t(FloorToInt(kernel*1000000.f));
    int duration=int(unsigned(milliseconds)+unsigned(FloorToInt(kernel*1000.f)));
    auto clientStats=clients->GetStats(duration);
    auto wireStats=connection->GetStats(duration);
    auto span=uint64_t(int(unsigned(milliseconds)*1000u));
    std::vector<NetRate> wire,local;                                            // 0x9f7a40
    wireStats.Rates(wire,columns,wireStats.end-span,wireStats.end,window);
    clientStats.Rates(local,columns,clientStats.end-span,clientStats.end,window);
    int next=128;
    for (int i=0;i<columns;++i) {
        auto a=std::max(local[i].sent,local[i].received);
        auto b=std::max(wire[i].sent,wire[i].received);
        auto peak=CeilToInt(std::max(b,a));
        while (next<peak && next<0x40000000) next*=2;
    }
    if (next>=scale) {
        updated.Reset();
        scale=next;
    } else if (updated.ElapsedSeconds()>=1.) {
        scale>>=1;
        updated.Reset();
    }

    auto ordinate=[=](unsigned i) { return float(unsigned(bottom)-((i*unsigned(plotHeight))>>2)); };
    for (unsigned i=0;i<5;++i)
        canvas.Text(gpg::STR_Printf("%5d",int(i)*(scale>>2)).c_str(),{float(x+1),ordinate(i)},~0u);

    canvas.Solid(~0u);
    canvas.Line(Vertex(l,t),Vertex(r,t));
    canvas.Line(Vertex(r,t),Vertex(r,b));
    canvas.Line(Vertex(r,b),Vertex(l,b));
    canvas.Line(Vertex(l,b),Vertex(l,t));
    float axis=float(left-1);
    canvas.Line(Vertex(axis,float(bottom)),Vertex(axis,float(top)));
    for (unsigned i=0;i<5;++i)
        canvas.Line(Vertex(axis,ordinate(i)),Vertex(r,ordinate(i)));
    float pixels=float(plotHeight)/float(scale);
    Plot(canvas,wire,left,bottom,pixels,0xffff0000,0xff0000ff);
    Plot(canvas,local,left,bottom,pixels,0xffff8080,0xff8080ff);
}

void DrawBandwidth(PrimBatcher& batch,IClientManager* clients,int x,int y,int width,int height) {
    BatchCanvas canvas(batch);
    graph.Draw(canvas,clients,x,y,width,height);
}
} // namespace Moho::draw
