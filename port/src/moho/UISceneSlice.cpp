#include "UISceneSlice.h"
#include "UISceneTextures.h"

namespace Moho::ui {
void SceneSlice::SetTextures(Element& item,const Paths& paths,ID3DDeviceResources* device,
                             SceneTextures* queue) {
    for (unsigned i=0;i<Count(item.kind);++i) item.style.textures[i]=paths[i];
    Refresh(item,device,queue);
}

void SceneSlice::Refresh(Element& item,ID3DDeviceResources* device,SceneTextures* queue) {
    auto n=Count(item.kind);
    const auto& paths=item.style.textures;
    for (unsigned i=0;i<n;++i) if (paths[i].empty()) sheets[i].reset();
    // Empty names clear their prior sheet but still register the widget,
    // and the immediate PC path offers even an empty name to the loader.
    for (unsigned i=0;i<n;++i) {
        if (queue && queue->collecting) queue->Queue(paths[i],item);
        else {
            sheets[i]=device?device->LoadTexture(paths[i].c_str(),nullptr,false):nullptr;
            if (sheets[i]) sheets[i]->GetTexture();
        }
    }
}
} // namespace Moho::ui
