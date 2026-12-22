#include "ViewportList.h"
#include "ViewportIndicators.h"
#include "MauiFrame.h"
#include "SceneRender.h"
#include "SceneTargets.h"
#include "SimVectorCount.h"
#include "StatValues.h"
#include "TimeBar.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <mutex>

namespace Moho::draw {
namespace {
struct SceneStat {
    const char* name;
    EStatType type;
    StatItem* item=nullptr;
    std::uint64_t generation=0;

    // Keep the mode chosen by the user after the first lookup. The stats
    // tree can remove an existing leaf while a viewport continues to live.
    template<class T> void Set(T value) {
        auto& stats=EngineStats::Get();
        std::unique_lock guard(stats.mMutex);
        if (!item || generation!=stats.mRemovalGeneration) {
            bool created=false;
            item=stats.FindUnlocked(name,true,&created);
            if (created) item->SetType(type);
            SetStatMode(*item,STAT_PULSE_NONE);
            generation=stats.mRemovalGeneration;
        }
        SetStatValue(*item,value);
    }
};
SceneStat unitCount{"Render_UnitCount",STAT_TYPE_INT};
SceneStat frameTime{"Frame_Time",STAT_TYPE_FLOAT};
SceneStat frameRate{"Frame_FPS",STAT_TYPE_FLOAT};
} // namespace

void SceneFrameTime::Update(int beat,float part,float elapsed) {
    fraction=part;
    seconds=gpg::AddOrdered(seconds*.9f,elapsed*.1f);
    tick=beat;
    frameTime.Set(seconds*1000.f);
    frameRate.Set(1.f/seconds);
}

void ViewportList::Host::UpdateView(ViewportIndicators& view) { view.UpdateView(); }
void ViewportList::Host::PrepareView(ViewportIndicators& view) { view.PrepareView(); }

void ViewportList::Add(ViewportIndicators& view,int head,int priority) {
    Remove(view);
    auto index=std::upper_bound(entries.begin(),entries.end(),priority,
        [](int value,const Entry& e) { return value<e.priority; })-entries.begin();
    if (entries.size()==entries.capacity())
        entries.reserve(SimVectorAppendCapacity<12>(entries.size()));
    entries.insert(entries.begin()+index,{&view,head,priority});
}
void ViewportList::Remove(const ViewportIndicators& view) {
    auto it=std::find_if(entries.begin(),entries.end(),[&](const Entry& e) { return e.view==&view; });
    if (it!=entries.end()) entries.erase(it);
}
void ViewportList::SetHidden(CMauiControl& control,ViewportIndicators& view,int priority,bool hide) {
    control.CMauiControl::SetHidden(hide);
    // Registration follows the requested state even when Lua vetoes a
    // change to the control's own hidden flag.
    if (hide) Remove(view);
    else if (auto* frame=dynamic_cast<CMauiFrame*>(control.mRootFrame))
        Add(view,frame->GetTargetHead(),priority);
}

void ViewportList::Render(Host& host,const SceneTargets& targets) {
    TimeBarScope timer("Render");
    if (rendering) return;
    rendering=true;
    struct Reset { ~Reset() { rendering=false; } } reset;
    unitCount.Set(0);
    host.ResetCounters();
    for (std::size_t i=0;i<entries.size();++i) {
        auto* view=entries[i].view;
        host.UpdateView(*view);
        if (i<entries.size()) host.PrepareView(*entries[i].view);
    }
    SceneFrameTime::displayedFraction=SceneFrameTime::fraction;
    ++SceneFrameTime::started;
    using Snap=ScreenSnapSettings;
    for (unsigned head=0;head<targets.heads;++head) {
        if (SceneRenderSettings::onlyFirstView && !entries.empty()) {
            List first{entries.front()};
            host.DrawHead(head,first,0,0);
            continue;
        }
        if (Snap::snap && !head) {
            Snap::snap=false;
            host.DrawHead(0,entries,0,0);
            host.Capture(0,0,true,targets.refraction[0]);
            Snap::snap=true;
            for (int row=0;row<Snap::rows;++row) {
                for (int col=0;col<Snap::columns;++col) {
                    host.DrawHead(0,entries,row,col);
                    host.Capture(row,col,false,targets.refraction[0]);
                }
            }
            ++Snap::sequence;
            Snap::snap=false;
        }
        host.DrawHead(head,entries,0,0);
    }
    ++SceneFrameTime::completed;
}
} // namespace Moho::draw
