#include "mauiframe_native.h"
#include "viewportlist_fixture.h"
#include "../src/moho/ViewportList.h"
#include "../src/moho/ViewportIndicators.h"
#include "../src/moho/SceneTargets.h"
#include "../src/moho/D3DResources.h"
#include "../src/moho/SceneRender.h"
#include "../src/moho/StatValues.h"

namespace mauitest {
using namespace Moho::draw;
using Snap=ScreenSnapSettings;
using Clock=SceneFrameTime;
struct Color final : ID3DRenderTarget {
    std::shared_ptr<gpg::gal::RenderTarget> GetTarget() const override { return {}; }
};
struct Native : FrameRoot,ViewportList::Host {
    std::unique_ptr<CMauiControl> window;
    SceneTargets single,dual{true};
    const SceneTargets* targets=nullptr;
    ViewportIndicators controls[viewCount];
    ViewportList views;
    bool recursive=false;
    U Index(const ViewportIndicators& v) { return U(&v-controls); }
    void Begin() {
        window=std::make_unique<CMauiControl>(Global("window"));
        window->mRootFrame=frame.get();
        single.refraction[0]=dual.refraction[0]=std::make_shared<Color>();
    }
    void Hide(bool hide,int head,int priority) {
        frame->SetTargetHead(head);
        views.SetHidden(*window,controls[0],priority,hide);
        std::printf(" V%u",unsigned(window->IsHidden()));
    }
    void Add(U id,int head,int priority) { views.Add(controls[id],head,priority); }
    void Remove(U id) { views.Remove(controls[id]); }
    void List(const ViewportList::List& entries) {
        for (auto& e:entries) PrintItem(Index(*e.view),e.head,e.priority);
    }
    void Report() {
        std::printf(" L%u",unsigned(views.Entries().capacity()));
        List(views.Entries());
    }
    void Configure(U i) {
        targets=i&1?&dual:&single;
        SceneRenderSettings::onlyFirstView=bool(i&2);
        Snap::snap=bool(i&4);
        Snap::rows=int(i%5)-1;
        Snap::columns=int(i%7)-2;
        recursive=bool(i&8);
    }
    void UpdateTime(int tick,float part,float elapsed) { Clock::Update(tick,part,elapsed); }
    void ResetCounters() override {
        Check(!EngineStats::Get().GetItem("Render_UnitCount")->mValue);
        std::printf(" Z");
    }
    void UpdateView(ViewportIndicators& v) override { std::printf(" U%u",Index(v)); }
    void PrepareView(ViewportIndicators& v) override { std::printf(" P%u",Index(v)); }
    void DrawHead(U head,const ViewportList::List& entries,int row,int col) override {
        PrintDraw(head,row,col,Snap::snap,U(entries.size()));
        List(entries);
        if (recursive) {
            recursive=false;
            views.Render(*this,*targets);
        }
    }
    void Capture(int row,int col,bool preview,std::shared_ptr<ID3DRenderTarget> target) override {
        Check(target==targets->refraction[0]);
        PrintCapture(row,col,preview,Snap::snap,Snap::sequence);
    }
    void Show() {
        views.Render(*this,*targets);
        auto& stats=EngineStats::Get();
        auto* time=stats.GetItem("Frame_Time",false);
        auto* rate=stats.GetItem("Frame_FPS",false);
        auto* units=stats.GetItem("Render_UnitCount",false);
        Check(time && rate && units);
        Check(time->mType==1 && rate->mType==1 && units->mType==2);
        PrintFrame(Clock::tick,Bits(Clock::fraction),Bits(Clock::displayedFraction),
                   Bits(Clock::seconds),Clock::started,Clock::completed,time->mValue,rate->mValue,
                   units->mValue,Snap::snap,Snap::sequence);
        units->mValue=73;
    }
    void Finish() {
        auto& stats=EngineStats::Get();
        stats.Remove("Frame");
        stats.Remove("Render");
        Clock::Update(123,.5f,.25f);
        Check(stats.GetItem("Frame_Time",false) && stats.GetItem("Frame_FPS",false));
        window.reset();
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    return mauitest::ViewportCases<mauitest::Native>(argc,argv);
}
