#include "UIScene.h"
#include "UISceneMenu.h"
#include "UISceneRadial.h"
#include "UISceneEdit.h"
#include "UISceneScrollBar.h"
#include "UISceneSlider.h"
#include "GameSort.h"
#include "MauiEvent.h"
#include "SimVectorCount.h"
#include "gpg/Bdf.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <cstring>
#include <iterator>

namespace Moho::ui {
namespace {
using Byte=std::uint8_t;
using Word=std::uint32_t;
// Packed section offsets are fixed at four bytes, regardless of host bitness.
// The eighteenth table holds animations, which have a different base record.
constexpr unsigned stride[]={128,108,124,120,156,148,136,144,164,120,156,140,
                             128,152,136,156,128};
Word Read(const Byte* p) {
    Word v;
    std::memcpy(&v,p,4);
    return v;
}
float Real(const Byte* p) {
    float v;
    std::memcpy(&v,p,4);
    return v;
}
struct Section {
    const gpg::Bdf& file;
    const Byte *begin,*end;

    const Byte* Resolve(const Byte* slot,Word n,Word size) const {
        auto* p=file.Resolve(0,unsigned(slot-begin));
        if (!p || p<begin || p>end || n>std::size_t(end-p)/size) return nullptr;
        return p;
    }
    bool String(const Byte* slot,std::string& out) const {
        auto* p=Resolve(slot,1,1);
        if (!p) return false;
        auto* zero=static_cast<const Byte*>(std::memchr(p,0,end-p));
        if (!zero) return false;
        out.assign(reinterpret_cast<const char*>(p),zero-p);
        return true;
    }
    bool UV(const Byte* slot,gpg::Rect2f& r) const {
        auto* p=Resolve(slot,1,16);
        if (!p) return false;
        r={Real(p),Real(p+4),Real(p+8),Real(p+12)};
        return true;
    }
    bool Style(const Byte* p,Element& e) const {
        auto& s=e.style;
        switch (e.kind) {
        case Kind::Image:
            e.enabled=false;                                                     // 0xb178c0
            s.image.tiled=Read(p+124)==1;                                        // 0xb17a60
            s.opacity=gpg::LoadX87(Real(p+108));
            s.color=Read(p+120);
            return String(p+112,s.textures[0]) && UV(p+116,s.uv);
        case Kind::Radial: {                                                    // 0xb1e7d0
            auto& wheel=s.widget.Radial();
            wheel.mode=int(Read(p+108));
            wheel.retain=Read(p+112)!=0;
            wheel.pointerId=Read(p+116);
            wheel.sectorId=Read(p+120);
            return true;
        }
        case Kind::RadioGroup:
            e.skipHit=true;
            s.radioAxis=int(Read(p+108));
            s.radioAnimate=Read(p+112)!=0;
            return true;
        case Kind::Checkbox:
        case Kind::Toggle:
            s.opacity=gpg::LoadX87(Real(p+108));
            for (unsigned j=0;j<8;++j) if (!String(p+112+4*j,s.textures[j])) return false;
            if (e.kind==Kind::Toggle) s.textures[8]=s.textures[Read(p+144)?3:0]; // 0xb1ee80
            e.checked=Read(p+144)==1;
            s.color=Read(p+152);
            return UV(p+148,s.uv);
        case Kind::Button:
            s.opacity=Real(p+108);
            for (unsigned j=0;j<4;++j) if (!String(p+112+4*j,s.textures[j])) return false;
            s.color=Read(p+132);
            return UV(p+128,s.uv);
        case Kind::Label:
            e.enabled=false;                                                     // 0xb1aba0
            s.color=Read(p+116);
            s.shadow=Read(p+120)!=0;
            s.wrap=Read(p+140)!=0;
            s.localize=Read(p+144)==1;
            s.horizontal=int(Read(p+128));
            s.vertical=int(Read(p+132));
            return String(p+108,s.font) && String(p+112,s.text);
        case Kind::Slider: {                                                   // 0xb24240
            auto& slider=s.widget.Slider();
            for (unsigned j=0;j<4;++j) if (!String(p+108+4*j,s.textures[j])) return false;
            s.opacity=gpg::LoadX87(Real(p+124));
            slider.axis=int(Read(p+128));
            slider.step=int(Read(p+132));
            s.color=Read(p+136);
            return true;
        }
        case Kind::Scroll: {                                                   // 0xb229e0
            auto& bar=s.widget.Scroll();
            bar.targetId=Read(p+108);
            s.opacity=gpg::LoadX87(Real(p+116));
            s.color=Read(p+160);
            if (!String(p+112,bar.background)) return false;
            for (unsigned j=0;j<9;++j)
                if (!String(p+124+4*j,bar.paths[j])) return false;
            return true;
        }
        case Kind::List:                                                       // 0xb1c630
            s.list.selection=Read(p+112)!=0;
            s.list.hover=Read(p+116)!=0;
            s.color=Read(p+120);
            s.list.background=Read(p+124);
            s.list.selectedColor=Read(p+128);
            s.list.selectedBackground=Read(p+132);
            s.list.hoverColor=Read(p+136);
            s.list.hoverBackground=Read(p+140);
            return String(p+108,s.font);
        case Kind::Edit: {                                                    // 0xb14e10
            if (!String(p+112,s.font) || !String(p+132,s.text)) return false;
            auto& box=s.widget.Edit();
            s.color=Read(p+116);
            box.selectedColor=Read(p+120);
            box.highlight=Read(p+124);
            s.shadow=Read(p+128)!=0;
            box.caretColor=Read(p+136);
            box.period=Real(p+140);
            box.low=Real(p+144);
            box.high=Real(p+148);
            EditBox(e).SetText(s.text);
            box.caret.limit=int(Read(p+152));
            return true;
        }
        case Kind::Movie:
            s.opacity=Real(p+112);
            s.movieLoop=Read(p+116)==1;
            return Read(p+108)==~Word(0) || String(p+108,s.text);
        case Kind::Frame:
            s.opacity=Real(p+108);
            for (unsigned j=0;j<3;++j) if (!String(p+112+4*j,s.textures[j])) return false;
            s.color=Read(p+124);
            return true;
        case Kind::Frame9:
            s.opacity=Real(p+108);
            for (unsigned j=0;j<9;++j) if (!String(p+112+4*j,s.textures[j])) return false;
            s.color=Read(p+148);
            return true;
        case Kind::Bar:                                                       // 0xb24c80
            s.fill=1.f;
            s.opacity=gpg::LoadX87(Real(p+108));
            s.barDirection=int(Read(p+116));
            s.barAdjustUV=Read(p+120)!=0;
            s.barStep=gpg::LoadX87(Real(p+124));
            s.barInteractive=Read(p+132)==1;
            s.color=Read(p+128);
            return String(p+112,s.textures[0]);
        default:
            return true;
        }
    }
    bool Events(const Byte* p,Element& e) const {
        auto count=Read(p+8);
        auto* events=Resolve(p+12,count,12);
        if (count && !events) return false;
        for (Word i=0;i<count;++i) {
            const auto* event=events+i*12;
            Word n=Read(event+4);
            const auto* args=Resolve(event+8,n,8);
            if (n && !args) return false;
            std::vector<Action> actions(n);
            for (Word j=0;j<n;++j) {
                if (!String(args+j*8,actions[j].name) ||
                    !String(args+j*8+4,actions[j].argument)) return false;
            }
            e.events.emplace(int(Read(event)),std::move(actions));
        }
        return true;
    }

    // Common initialization used by each widget constructor, 0xb11770.
    bool Initialize(const Byte* p,Element& e,const gpg::Rect2i* viewport) const {
        auto* r=Resolve(p+16,1,28);
        if (!r || !String(p+20,e.name)) return false;
        if (Read(p+24)!=~Word(0) && !String(p+24,e.tooltip)) return false;
        int x=viewport?viewport->x0:0,y=viewport?viewport->y0:0;
        e.rect={int(Read(r))+x,int(Read(r+8))+y,int(Read(r+4))+x,int(Read(r+12))+y};
        e.mUnknown18=Read(r+16);
        e.mUnknown1C=Read(r+20);
        e.rotation=Real(r+24);
        e.id=Read(p+28);
        e.visible=Read(p+32)==1;
        auto edge=[&](int pos) {return Layout::Edge{int(Read(p+pos)),int(Read(p+pos+4))};};
        e.layout={edge(36),edge(44),edge(52),edge(60),edge(68),edge(76),
                  int(Read(p+84)),int(Read(p+88))};
        e.selectionIndex=int(Read(p+92));
        e.skipHit=Read(p+96)==1;
        e.secondary=Read(p+100)==1;
        e.order=int(Read(p+104));
        return Events(p,e) && Style(p,e);
    }
};
} // namespace

bool Scene::Load(const gpg::Bdf& file,int w,int h,const gpg::Rect2i* viewport) {
    if (file.Count()!=1 || file.Size(0)<152) return false;
    const auto* data=file.Data(0);
    Section section{file,data,data+file.Size(0)};
    Scene next;
    next.width=int(Read(data));
    next.height=int(Read(data+4));
    std::vector<const Byte*> definitions;
    for (unsigned i=0;i<std::size(stride);++i) {
        const auto* table=data+8+i*8;
        Word count=Read(table);
        if (!count) continue;
        const auto* base=section.Resolve(table+4,count,stride[i]);
        if (!base) return false;
        for (Word j=0;j<count;++j) {
            auto* p=base+j*stride[i];
            auto& e=next.elements.emplace_back();
            e.kind=Kind(i);
            if (!section.Initialize(p,e,viewport)) return false;
            definitions.push_back(p);
        }
    }
    for (auto& e:next.elements) next.layers.push_back(&e);
    for (std::size_t i=0;i<definitions.size();++i) {
        auto* def=definitions[i];
        auto count=Read(def);
        auto* children=section.Resolve(def+4,count,4);
        if (count && !children) return false;
        auto* parent=next.layers[i];
        for (Word j=0;j<count;++j) {
            auto* child=next.Find(Read(children+4*j));
            if (!child) continue;
            // A malformed cycle cannot be laid out recursively.
            for (Control* p=parent;p;p=p->parent) if (p==child) return false;
            child->SetParent(parent);
        }
        if (parent->kind==Kind::Scroll) {
            auto& bar=parent->style.widget.Scroll();
            bar.target=next.Find(bar.targetId);
        }
        if (parent->kind==Kind::RadioGroup)
            if (auto* target=next.Find(Read(def+116))) parent->radioSelection=target->selectionIndex;
        if (parent->kind==Kind::Menu) SceneMenu(def).Initialize(*parent);
    }
    OrderLayers(next.layers,int(next.layers.size()));
    next.Arrange(w?w:next.width,h?h:next.height,viewport);
    *this=std::move(next);
    return true;
}

bool Element::Dispatch(const MauiEvent& event,const ActionSink& sink) {
    auto found=events.find(event.type);                                        // 0xb124e0
    if (found==events.end() || !sink) return false;
    bool result=false;
    for (const auto& action:found->second)
        result=sink(*this,event,action.name.c_str(),action.argument.c_str());
    return result;
}

void InsertLayer(LayerList& layers,std::size_t position,Element* item) {
    if (layers.size()==layers.capacity())
        layers.reserve(SimVectorAppendCapacity<4>(layers.size()));
    layers.insert(layers.begin()+position,item);
}

void OrderLayers(LayerList& layers,int budget) {
    GameSort(layers.begin(),layers.end(),budget,
             [](const Element* a,const Element* b) { return a->order<b->order; });
}

void Scene::AddLayer(Element& element) {
    InsertLayer(layers,layers.size(),&element);
    OrderLayers(layers,int(layers.size()));
}

void Scene::RaiseLayer(Element* element) {
    auto it=std::find(layers.begin(),layers.end(),element);
    if (it==layers.end()) return;
    layers.erase(it);
    layers.push_back(element);
}

void Scene::RemoveLayer(std::unique_ptr<Element>& element) {
    auto it=std::find(layers.begin(),layers.end(),element.get());
    if (it!=layers.end()) layers.erase(it);
    element.reset();
}

void Scene::Arrange(int w,int h,const gpg::Rect2i* viewport) {
    for (auto* e:layers) {
        e->Arrange(w,h,viewport);
        if (e->kind==Kind::Image) e->style.image.Tile(*e,unsigned(w),unsigned(h));
    }
}
Element* Scene::Find(unsigned id) const {
    for (auto* e:layers) if (e->id==id) return e;
    return nullptr;
}
Element* Scene::Find(const char* name) const {
    for (auto* e:layers) if (e->name==name) return e;
    return nullptr;
}
Element* Scene::Pick(int x,int y,bool includeSecondary) const {
    for (auto it=layers.rbegin();it!=layers.rend();++it) {
        auto* e=*it;
        if (!e->skipHit && (!e->secondary || includeSecondary) && e->Hit(x,y)) return e;
    }
    return nullptr;
}

Element* PickSceneControl(const std::vector<Scene*>& scenes,int x,int y,bool includeSecondary) {
    for (auto i=scenes.rbegin();i!=scenes.rend();++i) {
        auto* scene=*i;
        if (scene && scene->visible && scene->active)
            if (auto* e=scene->Pick(x,y,includeSecondary)) return e;
    }
    return nullptr;
}
} // namespace Moho::ui
