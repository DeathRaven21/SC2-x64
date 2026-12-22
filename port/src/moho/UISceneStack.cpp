#include "UISceneStack.h"
#include "UISceneButton.h"
#include "UISceneCheckbox.h"
#include "UISceneDisplay.h"
#include "UISceneEdit.h"
#include "UISceneScrollBar.h"
#include "UISceneSlider.h"
#include "UISceneSlice.h"
#include "UIStatusBar.h"
#include "UISceneTextures.h"
#include "UISceneTicks.h"
#include "../gpg/FloatMath.h"
#include <cstring>

namespace Moho::ui {
namespace {
using Byte=std::uint8_t;
using U=std::uint32_t;
template<class T> T Read(const Byte* p) {
    T value;
    std::memcpy(&value,p,sizeof(value));
    return value;
}
struct Section {
    const gpg::Bdf& file;
    const Byte *first,*end;
    const Byte* Resolve(const Byte* slot,U count,U stride) const {
        if (!count) return nullptr;
        auto* data=file.Resolve(0,unsigned(slot-first));
        return data && data>=first && data<=end && count<=std::size_t(end-data)/stride?data:nullptr;
    }
    bool Decode(AnimationKey& key,const Byte* p) const {
        key.mode=Read<int>(p);
        key.frame=Read<int>(p+4);
        U count=Read<U>(p+8);
        auto* values=Resolve(p+12,count,12);
        if (count && !values) return false;
        key.values.resize(count);
        for (auto& item:key.values) {
            item.id=Read<U>(values);
            auto* transform=Resolve(values+4,1,28);
            if (!transform) return false;
            std::memcpy(item.edges.data(),transform,16);
            std::memcpy(item.transform.data(),transform+16,12);
            item.opacity=Read<float>(values+8);
            values+=12;
        }
        return true;
    }
    bool Decode(SceneAnimation& animation,const Byte* p) const {
        auto* name=Resolve(p,1,1);
        if (!name || !std::memchr(name,0,end-name)) return false;
        animation.name=reinterpret_cast<const char*>(name);
        animation.rate=Read<int>(p+4);
        animation.loop=Read<U>(p+8)!=0;
        animation.last=Read<int>(p+12);
        U count=Read<U>(p+16);
        auto* tracks=Resolve(p+20,count,12);
        if (count && !tracks) return false;
        animation.tracks.resize(count);
        for (auto& track:animation.tracks) {
            U n=Read<U>(tracks+4);
            auto* keys=Resolve(tracks+8,n,16);
            if (n && !keys) return false;
            track.keys.resize(n);
            for (auto& key:track.keys) {
                if (!Decode(key,keys)) return false;
                keys+=16;
            }
            tracks+=12;
        }
        return true;
    }
    bool LoadAnimations(SceneEntry& entry) const {                             // 0xb200c0
        U count=Read<U>(first+144);
        auto* data=Resolve(first+148,count,24);
        if (count && !data) return false;
        for (U i=0;i<count;++i) {
            auto item=std::make_unique<SceneAnimation>();
            item->scene=entry.scene.get();
            if (!Decode(*item,data+24*i)) return false;
            entry.animations.Insert(i,std::move(item));
        }
        return true;
    }
};
} // namespace

Scene* SceneStack::Load(const char* alias,const char* name) {
    auto path=host.resolve?host.resolve(name):std::string(name);
    SceneEntry entry;
    entry.file=std::make_unique<gpg::Bdf>(host.files);
    std::int64_t ticks=0;
    unsigned bytes=0;
    if (entry.file->Load(path.c_str(),ticks,bytes)!=gpg::Bdf::Ok) return nullptr;
    entry.alias=alias;
    entry.scene=std::make_unique<Scene>();
    if (!entry.scene->Load(*entry.file,host.width,host.height,host.viewport)) return nullptr;
    // The group vtable applies this after the common control setup.
    for (auto* item:entry.scene->Layers())
        if (item->kind==Kind::Group) item->skipHit=true;                        // 0xb17820
    auto* data=entry.file->Data(0);
    if (!Section{*entry.file,data,data+entry.file->Size(0)}.LoadAnimations(entry)) return nullptr;
    auto* scene=entry.scene.get();
    if (host.display) host.display->scenes.reserve(host.display->scenes.size()+1);
    AppendScene(entries,std::move(entry));
    if (host.display) host.display->scenes.push_back(scene);
    if (host.device || host.textures) {
        auto width=unsigned(host.width?host.width:scene->width);
        auto height=unsigned(host.height?host.height:scene->height);
        SceneButton button;
        button.device=host.device;
        button.textures=host.textures;
        SceneCheckbox checkbox;
        checkbox.device=host.device;
        checkbox.textures=host.textures;
        for (auto* item:scene->Layers()) {
            if (item->kind==Kind::Image && (host.device || host.textures->collecting))
                item->style.image.Refresh(*item,host.device,host.textures,width,height);
            if (item->kind==Kind::Bar) UIStatusBar::Refresh(*item,host.device,host.textures);
            if (item->kind==Kind::Slider) item->style.widget.Slider().Initialize(*item,host.device);
            if (SceneSlice::Count(item->kind))
                item->style.widget.Slice().Refresh(*item,host.device,host.textures);
            if (item->kind==Kind::Scroll)
                item->style.widget.Scroll().Refresh(*item,host.device,host.textures);
            if (item->kind==Kind::Button) button.Initialize(*item);
            if (item->kind==Kind::Checkbox || item->kind==Kind::Toggle) checkbox.Initialize(*item);
        }
    }
    return scene;
}

void SceneStack::Release(SceneEntry& entry) {                                  // 0xb1ffb0
    for (auto* element:entry.scene->Layers()) {
        if (element==host.current) host.current=nullptr;
        if (element==host.capture) host.capture=nullptr;
        if (host.ticks && element==host.ticks->focus) host.ticks->focus=nullptr;
        if (host.textures) host.textures->Forget(*element);
    }
    if (host.display) {
        auto& scenes=host.display->scenes;
        auto it=std::find(scenes.begin(),scenes.end(),entry.scene.get());
        if (it!=scenes.end()) scenes.erase(it);
    }
    entry.scene.reset();
    entry.animations.items.clear();
    entry.file.reset();
}

void SceneStack::Remove(const char* alias) {
    for (auto it=entries.begin();it!=entries.end();++it) {
        if (it->alias!=alias) continue;
        Release(*it);
        entries.erase(it);
        return;
    }
}

void SceneStack::Clear() {
    for (auto& entry:entries) Release(entry);
    entries.clear();
    if (host.textures) host.textures->collecting=false;
    host.capture=nullptr;
}

void SceneStack::Raise(Scene* scene) {
    if (!Animations(scene)) return;
    RaiseScene(entries,scene);
    if (!host.display) return;
    auto& scenes=host.display->scenes;
    auto it=std::find(scenes.begin(),scenes.end(),scene);
    if (it!=scenes.end()) std::rotate(it,it+1,scenes.end());
}

void SceneStack::Lower(Scene* scene) {
    if (!Animations(scene)) return;
    LowerScene(entries,scene);
    if (!host.display) return;
    auto& scenes=host.display->scenes;
    auto it=std::find(scenes.begin(),scenes.end(),scene);
    if (it!=scenes.end()) std::rotate(scenes.begin(),it,it+1);
}

SceneAnimations* SceneStack::Animations(Scene* scene) {
    for (auto& item:entries) if (item.scene.get()==scene) return &item.animations;
    return nullptr;
}

void SceneStack::Update(float elapsed) {                                       // 0xb20f20
    elapsed=gpg::LoadX87(elapsed);
    for (auto& entry:entries) if (entry.scene->active) {
        for (auto* item:entry.scene->Layers()) if (item->enabled) {
            if (item->kind==Kind::Image) item->style.image.Update(*item,elapsed);
            if (item->kind==Kind::Edit) item->style.widget.Edit().Tick(elapsed);
            if (host.update) host.update(*item,elapsed);
        }
        for (auto& animation:entry.animations.items) animation->Update(elapsed);
    }
}
} // namespace Moho::ui
