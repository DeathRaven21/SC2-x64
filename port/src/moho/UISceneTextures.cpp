#include "UISceneTextures.h"
#include "D3DResources.h"
#include <algorithm>
#include <stdexcept>

namespace Moho::ui {
namespace {
template<class Set>
void Insert(Set& entries,const typename Set::value_type& value,std::size_t limit) {
    auto pos=entries.lower_bound(value);
    if (pos!=entries.end() && !entries.key_comp()(value,*pos)) return;
    if (entries.size()>=limit) throw std::length_error("map/set<T> too long");
    entries.insert(pos,value);
}
} // namespace

void LoadSceneSheet(std::shared_ptr<ID3DTextureSheet>& sheet,const std::string& path,Element& e,
                    ID3DDeviceResources* device,SceneTextures* textures) {
    if (path.empty()) sheet.reset();
    else if (textures && textures->collecting) textures->Queue(path,e);
    else {
        sheet=device?device->LoadTexture(path.c_str(),nullptr,false):nullptr;
        if (sheet) sheet->GetTexture();
    }
}

void SceneTextures::Queue(const std::string& name) {
    if (name.empty()) return;
    if (names.size()==0xffffffffu/28) throw std::length_error("vector<T> too long");
    names.push_back(name);
}

void SceneTextures::Queue(const std::string& name,Element& widget) {
    Queue(name);
    Insert(widgets,&widget,0x3ffffffeu);                                       // 0xb29e90, 0xb2ba50
}

void SceneTextures::Preload(ID3DDeviceResources* device) {
    std::sort(names.begin(),names.end());
    auto& handles=pending.mHandles;
    handles.reserve(names.size());
    for (const auto& name:names) {
        if (name.empty()) continue;
        if (handles.size()==0x1fffffffu) throw std::length_error("vector<T> too long");
        handles.push_back({device?device->RequestTexture(name.c_str()):nullptr});
    }
}

bool SceneTextures::Ready() const {
    for (const auto& handle:pending.mHandles) if (!handle.IsReady()) return false;
    return true;
}

void SceneTextures::Load(ID3DDeviceResources* device,const std::string& path) {
    auto texture=device?device->LoadTexture(path.c_str(),nullptr,false):nullptr;
    Insert(sheets,texture,0x1ffffffeu);                                        // 0xb29fe0, 0xb2bd70
}

void SceneTextures::Finalize(ID3DDeviceResources* device,
                             const std::function<void(Element&)>& onLoaded) {
    collecting=false;
    Release();
    for (const auto& name:names) Load(device,name);
    if (onLoaded)
        for (auto* widget:widgets) onLoaded(*widget);
    pending.Reset();
    ClearPending();
}

} // namespace Moho::ui
