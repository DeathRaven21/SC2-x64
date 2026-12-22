#include "UISceneMovie.h"
#include "CommandLine.h"
#include "PrimBatcher.h"
#include "QuadPrimitives.h"
#include <cmath>
#include <cstdint>

namespace Moho::ui {
SceneMovie::SceneMovie(Element& node,MauiMovieHost* host)
    : node(node),loop(node.style.movieLoop),path(node.style.text),host(host) {}

bool SceneMovie::Open(const char* name,bool fit,bool stream) {
    if (host && host->commandLine && host->commandLine->Find("/nomovie")) return false;
    path=name;
    player=host && host->create?host->create():nullptr;
    if (!player || !player->Open(path.c_str(),stream,label?subtitle:-1,audio)) {
        player.reset();
        playing=false;
        return false;
    }
    if (fit) {
        auto& r=node.rect;
        const float height=float(r.y1-r.y0),width=float(r.x1-r.x0);
        const float h=float(player->Height()),w=float(player->Width());
        if (h>0 && w>0) {
            float scale=height/h;
            if (scale*w>width) scale=width/w;
            // The original selects a single-precision scale, then computes
            // both inset distances on the x87 stack.
            const int dx=int(std::floor((double(width)-double(scale)*w)*.5));
            const int dy=int(std::floor((double(height)-double(scale)*h)*.5));
            r.x0+=dx;r.x1-=dx;r.y0+=dy;r.y1-=dy;
        }
    }
    return true;
}

void SceneMovie::Play() {
    if (!player) return;
    playing=true;
    player->Play(loop);
}
void SceneMovie::Stop() {
    if (!player) return;
    playing=false;
    player->Stop();
}
void SceneMovie::Pause(bool value) {
    if (player) player->Pause(value);
}
void SceneMovie::Suspend(bool value) {
    if (value) {
        suspended=true;
        Stop();
    } else if (suspended) {
        suspended=false;
        Play();
    }
}
void SceneMovie::Update() {
    if (suspended || !player) return;
    if (player->IsFinished()) {
        if (loop) player->Restart();
        else playing=false;
    } else player->Update(true);
    if (label) {
        const auto& value=player->Subtitle();
        if (label->style.text!=value) label->style.text=value;
    }
}

void SceneMovie::Draw(PrimitiveBatch& batch) const {
    if (!player || !playing) return;
    auto* render=dynamic_cast<PrimBatcher*>(&batch);
    for (unsigned i=0;i<3;++i) {
        auto sheet=player->Plane(i);
        if (render) render->SetSheet(i,std::move(sheet));
    }
    if (render) render->Override("TYUVMovie",true);
    const auto& a=node.rect;
    const gpg::Rect2f r{float(a.x0),float(a.y0),float(a.x1),float(a.y1)},uv{0,0,1,1};
    const double scaled=double(node.style.opacity)*-255.;
    // An invalid x87 integer conversion leaves the low alpha byte zero.
    const auto alpha=scaled>=-0x1p63 && scaled<0x1p63?std::uint32_t(std::int64_t(scaled)):0u;
    const auto color=0xffffffu-(alpha<<24);
    if (node.rotation!=0) {
        const draw::Point2 center{r.x0+(r.x1-r.x0)*.5f,r.y0+(r.y1-r.y0)*.5f};
        draw::DrawRotatedQuad(batch,r,uv,r,color,center,node.rotation);
    } else draw::DrawClippedQuad(batch,r,uv,r,color);
    batch.Flush();
}
} // namespace Moho::ui