#include "UISceneDraw.h"
#include "UIScenePath.h"
#include "UISceneScripts.h"
#include "UISceneImageDraw.h"
#include "UISceneCheckboxDraw.h"
#include "UISceneLabel.h"
#include "UISceneEditDraw.h"
#include "UISceneLabelFont.h"
#include "UISceneListDraw.h"
#include "UISceneScrollBarDraw.h"
#include "UISceneSlider.h"
#include "UISceneSlice.h"
#include "UISceneDisplay.h"
#include "UIStatusBar.h"
#include "BatchCache.h"
#include "D3DFont.h"
#include "Disk.h"
#include "DiskBdf.h"
#include "DoScript.h"
#include "Localization.h"
#include "PrimBatcher.h"
#include "QuadPrimitives.h"
#include "ScriptColor.h"
#include "VirtualFileSystem.h"
#include <algorithm>
#include <cmath>
#include <map>
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
struct FontFiles {
    std::vector<HANDLE> memory;
    bool Add(const char* path) {
        auto key=DISK_GetFileSystem()->Resolve(path);
        if (key.empty()) return false;
        auto bytes=DISK_CopyFile(key.c_str());
        if (!bytes.mBegin || !bytes.Size() || bytes.Size()>UINT32_MAX) return false;
        DWORD count=0;
        HANDLE handle=AddFontMemResourceEx(bytes.mBegin,DWORD(bytes.Size()),nullptr,&count);
        if (!handle) return false;
        memory.push_back(handle);
        return count!=0;
    }
    ~FontFiles() { for (auto handle:memory) RemoveFontMemResourceEx(handle); }
};
struct Stack {
    lua_State* L;
    int depth=lua_gettop(L);
    ~Stack() { lua_settop(L,depth); }
};
gpg::Rect2f Bounds(const Element& e) {
    return {float(e.rect.x0),float(e.rect.y0),float(e.rect.x1),float(e.rect.y1)};
}
bool Screen(PrimBatcher& batch,const ScenePainter::State& state) {
    float w=float(state.width),h=float(state.height);
    if (w<=0 || h<=0) return false;
    batch.Select("TAlphaBlendLinearSampleNoDepth");
    if (batch.Programs().Program()<0) return false;
    SceneDisplay::SetProjection(batch,state.width,state.height);
    return true;
}
} // namespace

struct ScenePainter::Graphics {
    ID3DDeviceResources& device;
    FontFiles files;
    CD3DFont::Cache cache;
    SceneFonts families;
    std::map<std::string,CD3DFont::Ptr> fonts;
    struct ListFace {
        SceneListFont<CD3DFont::Ptr> face;
        ListBox::Font metrics;
    };
    std::map<std::string,ListFace> listFonts;
    std::map<std::string,PrimBatcher::Sheet> textures;
    std::map<std::string,unsigned> colors;
    std::string error;
    unsigned images=0,labels=0;

    explicit Graphics(ID3DDeviceResources& r) : device(r) {}
    bool Fail(const std::string& what) {
        error=what;
        return false;
    }
    bool Tables(lua_State* L) {
        Stack stack{L};
        SceneScriptHost host;
        host.state=L;
        if (!families.Load(host)) return Fail("HUD font script");
        lua_newtable(L);
        LuaReference env(L,-1);
        if (!DoScript(L,"/lua/ui/ui_colors.lua",&env)) return Fail("HUD color script");
        lua_getfield(L,-1,"ui_colors");
        if (!lua_istable(L,-1)) return Fail("Missing ui_colors");
        lua_pushnil(L);
        while (lua_next(L,-2)) {
            unsigned color=0;
            if (lua_type(L,-2)==LUA_TSTRING && lua_isstring(L,-1) && SCR_ParseColor(lua_tostring(L,-1),color))
                colors[lua_tostring(L,-2)]=color;
            lua_pop(L,1);
        }
        return families.Size() && !colors.empty();
    }
    bool Prepare(const Element& e) {
        auto& style=e.style;
        if (e.kind==Kind::List && !listFonts.count(style.font)) {
            auto& entry=listFonts[style.font];
            entry.face.Resolve(style.font,families,[this](int size,const char* name) {
                return cache.Get(size,name);
            });
            if (entry.face.font) {
                entry.metrics=entry.face.Metrics();
                fonts.emplace(style.font,entry.face.font);
            }
        }
        if (e.kind==Kind::Label && !fonts.count(style.font)) {
            SceneLabelFont<CD3DFont::Ptr> face;
            auto fetch=[this](int size,const char* family) {
                return size>0?cache.Get(size,family):CD3DFont::Ptr{};
            };
            if (!face.Resolve(style.font,families,fetch) || face.size<=0)
                return Fail("Unknown font "+style.font);
            if (!face.font || face.font->Metrics().height<=0) return Fail("Missing font "+face.family);
            fonts.emplace(style.font,std::move(face.font));
        }
        if (SceneSlice::Count(e.kind) && style.widget.GetSlice()) return true;
        if (e.kind==Kind::Slider || (e.kind==Kind::Bar && style.image.sheet)) return true;
        if (style.image.sheet && (e.kind==Kind::Image || e.kind==Kind::Button ||
                                  e.kind==Kind::Checkbox || e.kind==Kind::Toggle)) return true;
        for (auto& name:style.textures) if (!name.empty() && !textures.count(name)) {
            auto sheet=device.LoadTexture(name.c_str(),nullptr,false);
            if (!sheet && SceneSlice::Count(e.kind)) continue;
            if (!sheet) return Fail("HUD texture "+name);
            if (e.kind==Kind::Image || SceneSlice::Count(e.kind)) sheet->GetTexture();
            textures.emplace(name,std::move(sheet));
        }
        return true;
    }
    bool BindList(ListBox& list) {
        auto* item=list.element;
        if (!item || item->kind!=Kind::List || !Prepare(*item)) return false;
        auto& entry=listFonts.at(item->style.font);
        list.trackHover=item->style.list.hover;
        list.font=entry.face.font?&entry.metrics:nullptr;
        return list.font!=nullptr;
    }
    bool List(PrimBatcher& batch,const Element& e,const State& state) {
        auto found=listFonts.find(e.style.font);
        if (found==listFonts.end()) return Fail("Unprepared list font "+e.style.font);
        auto& entry=found->second;
        if (!entry.face.font) return true;
        auto* active=state.list?state.list(e):nullptr;
        ListBox empty;
        auto& list=active && active->element==&e?*active:empty;
        list.font=&entry.metrics;
        list.trackHover=e.style.list.hover;
        DrawList(e,list,entry.face.Ascent(),
            [&](const char* text,float x,float y,unsigned color,float width) {
                entry.face.font->Draw(text,batch,{x,y,0},{1,0,0},{0,-1,0},color,width);
                ++labels;
            },
            [&](unsigned texture,const TextureVertex& a,const TextureVertex& b,
                const TextureVertex& c,const TextureVertex& d) {
                batch.SetTexture(BatchTextureCache::Get().Solid(texture));
                batch.DrawQuad(a,b,c,d);
            });
        return true;
    }
    bool Label(PrimBatcher& batch,const Element& e,const SceneLabel* retained=nullptr) {
        auto& s=e.style;
        if (s.text.empty()) return true;
        auto found=fonts.find(s.font);
        if (found==fonts.end()) return Fail("Unprepared font "+s.font);
        auto& font=found->second;
        const auto& metrics=font->Metrics();
        auto measure=[&](const char* text) { return font->Width(text); };
        SceneLabel label;
        if (!retained) {
            label.height=metrics.height;
            label.ascent=metrics.ascent;
            if (!s.wrap && s.text.find_first_of("\r\n\xe2")==std::string::npos)
                label.lines.push_back(s.text);
            else {
                label.text=s.text;
                label.Layout(int(unsigned(e.rect.x1)-unsigned(e.rect.x0)),s.wrap,measure);
            }
            label.ApplyView(s.widget.GetLabelView(),int(unsigned(e.rect.y1)-unsigned(e.rect.y0)));
            retained=&label;
        }
        retained->Draw(e,measure,[&](const char* text,float x,float y,unsigned color) {
            font->Draw(text,batch,{x,y},color);
        });
        ++labels;
        return true;
    }
    bool Paint(PrimBatcher& batch,const Element& e,const State& state) {
        // The default UIControl draw slot can be used by layout-only
        // groups. It flushes the queue even when the group has no area.
        if (e.kind==Kind::Group || e.kind==Kind::Menu || e.kind==Kind::RadioGroup ||
            e.kind==Kind::Radial) {
            if (auto draw=e.style.widget.GetDraw()) {                          // 0xb11be0
                batch.Flush();
                draw(e,batch);
            }
            return true;
        }
        if (auto n=SceneSlice::Count(e.kind)) {
            if (auto* slice=e.style.widget.GetSlice()) images+=slice->Draw(batch,e);
            else {
                // Const dynamic controls borrow the painter's cached sheets.
                SceneSlice cached;
                for (unsigned i=0;i<n;++i) {
                    auto it=textures.find(e.style.textures[i]);
                    if (it==textures.end()) return true;
                    cached.sheets[i]=it->second;
                }
                images+=cached.Draw(batch,e);
            }
            return true;
        }
        auto r=Bounds(e);
        // The PC image path (0xb17b70) passes signed edges through to the
        // quad renderer. Research links reverse Y before rotating the strip.
        if (r.x0==r.x1 || r.y0==r.y1) return true;
        if (e.kind!=Kind::Image && (r.x0>r.x1 || r.y0>r.y1)) return true;
        auto& s=e.style;
        if (e.kind==Kind::Label) return Label(batch,e);
        if (e.kind==Kind::List) return List(batch,e,state);
        if (e.kind==Kind::Slider) {
            if (auto* slider=s.widget.GetSlider()) slider->Draw(batch,e);
            return true;
        }
        if (e.kind==Kind::Scroll) {
            if (auto* bar=s.widget.GetScroll()) DrawScrollBar(batch,e,*bar);
            return true;
        }
        if (e.kind==Kind::Edit) {
            auto* data=s.widget.GetEdit();
            if (!data || !data->face.font) return true;
            auto& font=*data->face.font;
            DrawEdit(e,font.Metrics().ascent,font.Metrics().descent,
                [&](const char* text) { return font.Width(text); },
                [&](const char* text,float x,float y,unsigned color) {
                    font.Draw(text,batch,{x,y},color);
                },
                [&](unsigned texture,const TextureVertex& a,const TextureVertex& b,
                    const TextureVertex& c,const TextureVertex& d) {
                    batch.SetTexture(BatchTextureCache::Get().Solid(texture));
                    batch.DrawQuad(a,b,c,d);
                });
            return true;
        }
        if (state.surface && (e.kind==Kind::Movie || (e.kind==Kind::Image && s.textures[0].empty()))) {
            batch.Flush();
            if (!state.surface(e) || !Screen(batch,state)) return Fail("Custom image "+e.name);
            return true;
        }
        if (e.kind==Kind::Button && s.image.sheet) {
            DrawButtonQuad(batch,e,s.image.sheet);
            ++images;
            return true;
        }
        if (e.kind==Kind::Checkbox || e.kind==Kind::Toggle) {
            auto sheet=s.image.sheet;
            if (!sheet) {
                unsigned base=e.checked?3u:0u,index=base;
                if (e.kind==Kind::Toggle) {
                    index=e.ToggleTexture(state.hover!=&e?0u:state.pressed==&e?2u:1u);
                    if (s.textures[index].empty()) index=base;
                } else if (state.hover==&e) index+=state.pressed==&e?2u:1u;
                else if (unsigned(e.buttonState)<=2) index+=unsigned(e.buttonState);
                const auto& name=s.textures[index];
                if (!name.empty()) {
                    auto it=textures.find(name);
                    if (it==textures.end()) return Fail("Unprepared texture "+name);
                    sheet=it->second;
                }
            }
            DrawButtonQuad(batch,e,sheet);                                     // 0xb10b90,0xb1f1a0
            if (sheet) ++images;
            return true;
        }
        if (e.kind==Kind::Image) {
            auto sheet=s.image.sheet;
            if (!sheet && !s.textures[0].empty()) {
                auto it=textures.find(s.textures[0]);
                if (it==textures.end()) return Fail("Unprepared texture "+s.textures[0]);
                sheet=it->second;
            }
            DrawImage(batch,e,sheet);
            if (sheet) ++images;
            return true;
        }
        unsigned color=(s.color&0xffffffu)|
            unsigned(std::clamp(s.opacity,0.f,1.f)*float(s.color>>24))<<24;
        auto image=[&](unsigned index,gpg::Rect2f dest,gpg::Rect2f uv) {
            if (s.textures[index].empty()) return true;
            auto t=textures.find(s.textures[index]);
            if (t==textures.end()) return Fail("Unprepared texture "+s.textures[index]);
            batch.SetSheet(t->second);
            if (e.rotation==0.f)
                draw::DrawClippedQuad(batch,dest,uv,dest,color);
            else {
                draw::Point2 center{(dest.x0+dest.x1)*.5f,(dest.y0+dest.y1)*.5f};
                draw::DrawRotatedQuad(batch,dest,uv,dest,color,center,e.rotation);
            }
            ++images;
            return true;
        };
        switch (e.kind) {
        case Kind::Button: {
            unsigned index=!e.enabled?3u:state.hover!=&e?0u:state.pressed==&e?2u:1u;
            if (s.textures[index].empty()) index=0;
            return image(index,r,s.uv);
        }
        case Kind::Bar: {
            bool textured=s.image.sheet || !s.textures[0].empty();
            if (s.image.sheet) batch.SetSheet(s.image.sheet);
            else if (textured) {
                auto it=textures.find(s.textures[0]);
                if (it==textures.end()) return Fail("Unprepared status bar "+s.textures[0]);
                batch.SetSheet(it->second);
            } else if (s.barDirection==4) {
                batch.SetTexture(BatchTextureCache::Get().Solid(0xffffffffu));
            } else return true;
            UIStatusBar bar;
            bar.direction=s.barDirection;
            bar.opacity=s.opacity;
            bar.color=s.color;
            bar.uv=s.uv;
            bar.adjustUV=s.barAdjustUV;
            bar.step=s.barStep;
            bar.SetValue(s.fill);
            bar.Draw(batch,e.rect,textured);
            ++images;
            return true;
        }
        default: return true;
        }
    }
};

ScenePainter::ScenePainter(ID3DDeviceResources& r):g(std::make_unique<Graphics>(r)) {}
ScenePainter::~ScenePainter()=default;
bool ScenePainter::Initialize(lua_State* L) {
    if (!g->files.Add("/fonts/MGS65__U.TTF") || !g->files.Add("/fonts/ARIALN.TTF"))
        return g->Fail("PC interface fonts");
    return g->Tables(L);
}
bool ScenePainter::Load(Scene& scene,lua_State* L,const char* name,int w,int h) {
    auto key=ScenePath(name);
    auto path=DISK_GetFileSystem()->Resolve(key.c_str());
    BasicBDFLoadInterface io;
    gpg::Bdf file(io);
    Scene next;
    if (path.empty() || DISK_LoadBdf(file,path.c_str())!=gpg::Bdf::Ok || !next.Load(file,w,h))
        return g->Fail("HUD scene "+key);
    for (auto* e:next.Layers()) {
        if (e->style.localize) {
            auto& s=e->style.text;
            s=LOC_Fallback(LOC(L,s.c_str()));
        }
        if (e->kind==Kind::Slider) e->style.widget.Slider().Initialize(*e,&g->device);
        if (e->kind==Kind::Scroll) e->style.widget.Scroll().Refresh(*e,&g->device,nullptr);
        if (!Prepare(*e)) return false;
        if (e->kind==Kind::Image && e->style.image.tiled) {
            auto it=g->textures.find(e->style.textures[0]);
            if (it!=g->textures.end()) e->style.image.Tile(*e,unsigned(w),unsigned(h),it->second.get());
        }
    }
    scene=std::move(next);
    return true;
}
// A scene on the UI stack already owns its live widget state. Resolve
// any new script captions and fonts without reinitializing those widgets.
bool ScenePainter::PrepareLayers(Scene& scene,lua_State* L) {
    for (auto* e:scene.Layers()) {
        if (e->style.localize) {
            auto& text=e->style.text;
            text=LOC_Fallback(LOC(L,text.c_str()));
        }
        if (!Prepare(*e)) return false;
    }
    return true;
}

bool ScenePainter::PrepareList(ListBox& list) { return g->BindList(list); }

bool ScenePainter::Prepare(Element& e) {
    if (SceneSlice::Count(e.kind) && !e.style.widget.GetSlice())
        e.style.widget.Slice().Refresh(e,&g->device);
    if (e.kind==Kind::Edit) {
        auto fetch=[this](int size,const char* family) { return g->cache.Get(size,family); };
        e.style.widget.Edit().Prepare(e,g->families,fetch);
    }
    return g->Prepare(e);
}

bool ScenePainter::Prepare(const Element& e) { return g->Prepare(e); }
unsigned ScenePainter::Color(const char* name,unsigned fallback) const {
    auto it=g->colors.find(name);
    return it==g->colors.end()?fallback:it->second;
}
bool ScenePainter::Draw(PrimBatcher& batch,const SceneDisplay& display,unsigned head,const State& state) {
    g->images=g->labels=0;
    bool ok=true;
    display.Draw(head,batch,state.width,state.height,[&](const Scene& scene) {
        if (batch.Programs().Program()<0) {
            ok=g->Fail("HUD shader");
            return;
        }
        scene.Draw([&](const Element& e) { if (ok) ok=g->Paint(batch,e,state); });
    });
    return ok;
}
bool ScenePainter::Layout(const Element& e,SceneLabel& label,bool truncate) const {
    auto found=g->fonts.find(e.style.font);
    if (found==g->fonts.end()) return g->Fail("Unprepared font "+e.style.font);
    auto& font=found->second;
    label.height=font->Metrics().height;
    label.ascent=font->Metrics().ascent;
    label.SetText(e.style.text,nullptr,truncate,int(unsigned(e.rect.x1)-unsigned(e.rect.x0)),
                  e.style.wrap,[&](const char* text) { return font->Width(text); });
    return true;
}

bool ScenePainter::Draw(PrimBatcher& batch,const Scene& scene,const State& state) {
    return Draw(batch,scene,state,nullptr,nullptr);
}
bool ScenePainter::Draw(PrimBatcher& batch,const Scene& scene,const State& state,
                        const Element* control,const SceneLabel* label) {
    g->images=g->labels=0;
    if (!Screen(batch,state)) return g->Fail("HUD shader");
    bool ok=true;
    scene.Draw([&](const Element& e) {
        if (!ok) return;
        if (&e==control && e.kind==Kind::Label) ok=g->Label(batch,e,label);
        else ok=g->Paint(batch,e,state);
    });
    batch.Flush();
    return ok;
}
// Dynamic labels and icons are prepared once their script values are known.
bool ScenePainter::Draw(PrimBatcher& batch,const std::vector<Element>& elements,const State& state) {
    if (!Screen(batch,state)) return g->Fail("HUD shader");
    bool ok=true;
    for (const auto& e:elements)
        if (e.visible && !g->Paint(batch,e,state)) { ok=false;break; }
    batch.Flush();
    return ok;
}

float ScenePainter::LineHeight(const std::string& font) const {
    auto it=g->fonts.find(font);
    if (it==g->fonts.end()) return 0;
    const auto& m=it->second->Metrics();
    return m.height+m.externalLeading;
}
float ScenePainter::Width(const std::string& font,const char* text) const {
    auto it=g->fonts.find(font);
    return it==g->fonts.end() || !text?0:it->second->Width(text);
}
void ScenePainter::Wrap(Element& label,unsigned maxLines) const {
    auto found=g->fonts.find(label.style.font);
    if (found==g->fonts.end() || !maxLines) return;
    auto& font=found->second;
    float w=float(label.rect.x1-label.rect.x0);
    auto& text=label.style.text;
    if (w<=0 || text.empty()) return;
    for (auto& c:text) if (c=='\n' || c=='\t' || c=='\r') c=' ';
    if (font->Width(text.c_str())<=w) return;
    std::string result,line;
    unsigned used=1;
    auto from=text.find_first_not_of(' ');
    while (from!=std::string::npos) {
        auto to=text.find(' ',from);
        auto word=text.substr(from,to-from);
        auto next=line.empty()?word:line+' '+word;
        if (font->Width(next.c_str())>w) {
            if (used==maxLines || line.empty()) {
                if (line.empty()) line=word;
                while (!line.empty() && font->Width((line+"...").c_str())>w) {
                    auto offset=line.size()-1;
                    while (offset && (static_cast<unsigned char>(line[offset])&0xc0)==0x80) --offset;
                    line.resize(offset);
                }
                line+="...";
                break;
            }
            result+=line+'\n';
            line.clear();
            ++used;
        } else {
            line=std::move(next);
            if (to==std::string::npos) break;
            from=text.find_first_not_of(' ',to);
        }
    }
    text=result+line;
}

unsigned ScenePainter::Images() const { return g->images; }
unsigned ScenePainter::Labels() const { return g->labels; }
const std::string& ScenePainter::Error() const { return g->error; }
} // namespace Moho::ui
