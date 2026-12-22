#include "../src/moho/UISceneDisplay.h"
#include "scenebatch_fixture.h"

namespace resize {
using namespace Moho::ui;
inline void Change(U i,bool enable) {
    auto& display=SceneDisplay::Get();
    if (enable) display.RegisterUpdate(functions[i]);
    else display.UnregisterUpdate(functions[i]);
}
struct Batch {
    gpg::Matrix4 projection{},view{};
    bool pending=Pending(),dirty=false;
    void Flush() { resize::Flush();pending=false; }
    void Select(const char* name) { resize::Select(name); }
    void SetProjection(const gpg::Matrix4& p) {
        if (pending) Flush();
        projection=p;
        dirty=true;
    }
    void SetView(const gpg::Matrix4& v) {
        if (pending) Flush();
        view=v;
        dirty=true;
    }
};
struct Native {
    Scene scenes[3];
    SceneDisplay& display=SceneDisplay::Get();
    void Resize(U n,int w,int h) {
        display.NotifyUpdate();
        display.scenes.clear();
        for (U i=0;i<n;++i) {
            scenes[i].visible=Visible(i);
            display.scenes.push_back(scenes+i);
        }
        display.visible=Enabled();
        Batch batch;
        display.Draw(Head(),batch,Width(w),Height(h),[&](const Scene& scene) {
            Layer(U(&scene-scenes));
        });
        Print(&batch.projection,&batch.view,batch.dirty);
    }
    ~Native() {
        for (U i=0;i<count;++i) Change(i,false);
        display.NotifyUpdate();
        display.scenes.clear();
    }
};
} // namespace resize
int main(int argc,char** argv) { return resize::Cases<resize::Native>(argc,argv); }
