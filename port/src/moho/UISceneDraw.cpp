#include "UISceneDraw.h"
#include "UIScenePath.h"
#include "UISceneScripts.h"
#include "UISceneImageDraw.h"
#include "UISceneCheckboxDraw.h"
#include "UISceneLabel.h"
#include "UISceneEditDraw.h"
#include "UISceneLabelFont.h"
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
        if ((e.kind==Kind::Image || e.kind==Kind::Button || e.kind==Kind::Checkbox) && style.image.sheet) return true;
        for (auto& name:style.textures) if (!name.empty() && !textures.count(name)) {
            auto sheet=device.LoadTexture(name.c_str(),nullptr,false);
            if (!sheet) return Fail("HUD texture "+name);
            if (e.kind==Kind::Image) sheet->GetTexture();
            textures.emplace(name,std::move(sheet));
        }
        return true;
    }
    bool Label(PrimBatcher& batch,const Element& e) {
        auto& s=e.style;
        if (s.text.empty()) return true;
        auto found=fonts.find(s.font);
        if (found==fonts.end()) return Fail("Unprepared font "+s.font);
        auto& font=found->second;
        const auto& metrics=font->Metrics();
        SceneLabel label;
        label.height=metrics.height;
        label.ascent=metrics.ascent;
        auto measure=[&](const char* text) { return font->Width(text); };
        if (!s.wrap && s.text.find_first_of("\r\n\xe2")==std::string::npos)
            label.lines.push_back(s.text);
        else {
            label.text=s.text;
            label.Layout(int(unsigned(e.rect.x1)-unsigned(e.rect.x0)),s.wrap,measure);
        }
        label.Draw(e,measure,[&](const char* text,float x,float y,unsigned color) {
            font->Draw(text,batch,{x,y},color);
        });
        ++labels;
        return true;
    }
    bool Paint(PrimBatcher& batch,const Element& e,const State& state) {
        auto r=Bounds(e);
        if (r.x0>=r.x1 || r.y0>=r.y1) return true;
        auto& s=e.style;
        if (e.kind==Kind::Label) return Label(batch,e);
        if (e.kind==Kind::Edit) {
            auto* data=s.edit.Get();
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
        if (e.kind==Kind::Checkbox) {
            auto sheet=s.image.sheet;
            if (!sheet) {
                auto index=e.checked?3u:0u;
                if (state.hover==&e) index+=state.pressed==&e?2u:1u;
                else if (unsigned(e.buttonState)<=2) index+=unsigned(e.buttonState);
                const auto& name=s.textures[index];
                if (!name.empty()) {
                    auto it=textures.find(name);
                    if (it==textures.end()) return Fail("Unprepared texture "+name);
                    sheet=it->second;
                }
            }
            DrawCheckbox(batch,e,sheet);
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
        case Kind::Toggle: {
            unsigned base=e.checked?3u:0u;
            unsigned index=e.ToggleTexture(state.hover!=&e?0u:state.pressed==&e?2u:1u);
            if (s.textures[index].empty()) index=base;
            return image(index,r,s.uv);
        }
        case Kind::Button: {
            unsigned index=!e.enabled?3u:state.hover!=&e?0u:state.pressed==&e?2u:1u;
            if (s.textures[index].empty()) index=0;
            return image(index,r,s.uv);
        }
        case Kind::Frame: {
            auto width=[&](unsigned i) {
                auto it=textures.find(s.textures[i]);
                return it==textures.end()?0.f:it->second->GetSize().x;
            };
            float middle=(r.x0+r.x1)*.5f;
            float left=std::min(middle,r.x0+width(0)),right=std::max(middle,r.x1-width(2));
            return image(0,{r.x0,r.y0,left,r.y1},s.uv) &&
                   image(1,{left,r.y0,right,r.y1},s.uv) &&
                   image(2,{right,r.y0,r.x1,r.y1},s.uv);
        }
        case Kind::Frame9: {
            // Keep the corners at their own texel size. Stretch the edge
            // and center sections to the current dimensions of the box.
            auto size=[&](unsigned i) {
                auto it=textures.find(s.textures[i]);
                if (it==textures.end()) return draw::Point2{};
                auto d=it->second->GetSize();
                return draw::Point2{float(d.x),float(d.y)};
            };
            auto tl=size(0),br=size(8);
            const float midX=(r.x0+r.x1)*.5f,midY=(r.y0+r.y1)*.5f;
            const float x[]={r.x0,std::min(midX,r.x0+tl.x),std::max(midX,r.x1-br.x),r.x1};
            const float y[]={r.y0,std::min(midY,r.y0+tl.y),std::max(midY,r.y1-br.y),r.y1};
            for (unsigned j=0;j<3;++j) for (unsigned i=0;i<3;++i)
                if (x[i+1]>x[i] && y[j+1]>y[j] &&
                    !image(3*j+i,{x[i],y[j],x[i+1],y[j+1]},s.uv)) return false;
            return true;
        }
        case Kind::Bar: {
            bool textured=!s.textures[0].empty();
            if (textured) {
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
    auto key=ScenePath(name,SceneWindowSuffix().c_str());
    auto path=DISK_GetFileSystem()->Resolve(key.c_str());
    BasicBDFLoadInterface io;
    gpg::Bdf file(io);
    Scene next;
    if (path.empty() || DISK_LoadBdf(file,path.c_str())!=gpg::Bdf::Ok || !next.Load(file,w,h))
        return g->Fail("HUD scene "+key);
    for (auto* e:next.Layers()) {
        if (e->style.localize) {
            auto& s=e->style.text;
            s=LOC(L,s.c_str());
            if (s.compare(0,5,"<LOC ")==0) {
                auto end=s.find('>');
                if (end!=std::string::npos) s.erase(0,end+1);
            }
        }
        if (!Prepare(*e)) return false;
        if (e->kind==Kind::Image && e->style.image.tiled) {
            auto it=g->textures.find(e->style.textures[0]);
            if (it!=g->textures.end()) e->style.image.Tile(*e,unsigned(w),unsigned(h),it->second.get());
        }
    }
    scene=std::move(next);
    return true;
}
bool ScenePainter::Prepare(Element& e) {
    if (e.kind==Kind::Edit) {
        auto fetch=[this](int size,const char* family) { return g->cache.Get(size,family); };
        e.style.edit.Ensure().Prepare(e,g->families,fetch);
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
bool ScenePainter::Draw(PrimBatcher& batch,const Scene& scene,const State& state) {
    g->images=g->labels=0;
    if (!Screen(batch,state)) return g->Fail("HUD shader");
    bool ok=true;
    scene.Draw([&](const Element& e) { if (ok) ok=g->Paint(batch,e,state); });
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
