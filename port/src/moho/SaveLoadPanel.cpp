#include "SaveLoadPanel.h"
#include "SaveLoadModel.h"
#include "SaveSlot.h"
#include "SavedGameFile.h"
#include "Localization.h"
#include <algorithm>
#include <filesystem>
#include <map>
#include <set>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace Moho::ui {
namespace {
namespace fs=std::filesystem;
using Rect=gpg::Rect2i;
using Mode=SaveLoadPanel::Mode;
using Result=SaveLoadPanel::Result;
using Action=SaveLoadPanel::Action;

std::string KeyName(std::string name) {
    for (char& c:name) if ('A'<=c && c<='Z') c=char(c+'a'-'A');
    return name;
}
bool IsSlot(const std::string& name) {
    if (!ValidSaveSlot(name)) return false;
    DWORD attr=GetFileAttributesA(name.c_str());
    return attr!=INVALID_FILE_ATTRIBUTES &&
           !(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DEVICE)) &&
           IsSavedGame(name);
}
bool Bound(const Element& e,int code,const char* name) {
    auto it=e.events.find(code);
    if (it==e.events.end()) return false;
    for (auto& a:it->second) if (a.name==name) return true;
    return false;
}
std::string Local(lua_State* L,const char* name,const char* fallback) {
    std::string source=std::string("<LOC ")+name+">"+fallback;
    auto value=LOC(L,source.c_str());
    if (value.empty() || value==name || value.compare(0,5,"<LOC ")==0) return fallback;
    return value;
}
} // namespace

struct SaveLoadPanel::Data {
    Scene scene;
    ScenePainter* painter=nullptr;
    saveui::Manager model;
    std::set<std::string> occupied;
    std::map<std::string,std::string> labels;
    std::string error;
    int first=0,rows=0;
    float line=0;
    bool open=false;
    Element *primary=nullptr,*cancel=nullptr,*list=nullptr,*edit=nullptr,*track=nullptr;
    enum { Highlight, Mark, ThumbTop, ThumbBody, ThumbBottom, Name, Message, Begin };
    std::vector<Element> overlay;

    bool Setup(ScenePainter& p,lua_State* L,int w,int h) {
        if (!p.Load(scene,L,"frontend_manager",w,h)) return false;
        painter=&p;
        for (auto name:{"b_01","b_02","b_03","label_title","label_b01","label_b02","label_b03",
                        "edit_name","lb_manager","blue_overlay","scrollbar","scrollbar_up",
                        "scrollbar_down","scrollbar_down_end","g_exclusions"})
            if (!scene.Find(name)) return false;
        primary=scene.Find("b_01");
        cancel=scene.Find("b_03");
        list=scene.Find("lb_manager");
        edit=scene.Find("edit_name");
        track=scene.Find("scrollbar");
        // These are the bindings registered by the PC branch at 0xc8c6b0.
        if (!Bound(*primary,22,"ManagerButton1Handler") ||
            !Bound(*scene.Find("b_02"),22,"ManagerButton2Handler") ||
            !Bound(*cancel,22,"ManagerButton3Handler") || !Bound(*list,5,"ManagerListSelect"))
            return false;
        scene.Find("g_exclusions")->SetVisible(false);
        // Deletion is intentionally unavailable in the local player.
        scene.Find("b_02")->enabled=false;
        scene.Find("label_b02")->style.color=0xff8699abu;
        labels["button_delete"]=Local(L,"button_delete","DELETE");
        labels["button_close"]=Local(L,"button_close","CLOSE");
        labels["save_title"]=Local(L,"save_title","SAVE GAME");
        labels["load_title"]=Local(L,"load_title","LOAD GAME");
        labels["button_save"]=Local(L,"button_save","SAVE");
        labels["button_load"]=Local(L,"button_load","LOAD");
        scene.Find("label_b02")->style.text=labels[model.secondary];
        scene.Find("label_b03")->style.text=labels[model.close];

        overlay.resize(Begin);
        for (auto i:{Highlight,Mark}) {
            auto& e=overlay[i];
            e.kind=Kind::Image;
            e.style.textures[0]=scene.Find("blue_overlay")->style.textures[0];
        }
        for (int i=ThumbTop;i<=ThumbBottom;++i) {
            auto& e=overlay[i];
            e.kind=Kind::Image;
            const char* part=i==ThumbTop?"top":i==ThumbBody?"mid":"btm";
            e.style.textures[0]=std::string("/textures/ui/common/pc/frontend/common/scrollthumb_")+
                                part+"_u.dds";
        }
        for (auto i:{Name,Message}) {
            auto& e=overlay[i];
            e.kind=Kind::Label;
            e.style.font=list->style.font;
            e.style.vertical=1;
            e.style.shadow=true;
        }
        overlay[Message].style.horizontal=2;
        overlay[Message].style.color=0xffffc685;
        overlay[Name].style.color=0xfffdfcff;
        for (auto& e:overlay) if (!p.Prepare(e)) return false;
        line=p.LineHeight(list->style.font);
        if (!(line>=1)) return false;
        Layout();
        return true;
    }

    // Use the names in this session's working directory only. Keep collisions
    // with unrecognized files and directories out of the proposed new names.
    bool Scan() {
        struct File { fs::file_time_type time; std::string stem; };
        std::vector<File> files;
        occupied.clear();
        std::error_code ec;
        for (fs::directory_iterator it(".",ec),end;!ec && it!=end;it.increment(ec)) {
            auto leaf=it->path().filename().native();
            if (std::any_of(leaf.begin(),leaf.end(),[](auto c) {return unsigned(c)>127;})) continue;
            std::string name(leaf.begin(),leaf.end());
            occupied.insert(KeyName(name));
            if (!IsSlot(name)) continue;
            std::error_code stampError;
            auto stamp=it->last_write_time(stampError);
            if (!stampError) files.push_back({stamp,name.substr(0,name.size()-4)});
        }
        if (ec) {
            error="Could not list local saves.";
            return false;
        }
        std::sort(files.begin(),files.end(),[](const File& a,const File& b) {
            if (a.time!=b.time) return a.time>b.time;
            return a.stem<b.stem;
        });
        for (auto& file:files) model.entries.push_back(std::move(file.stem));
        return true;
    }
    bool Used(const std::string& stem) const {
        auto file=KeyName(stem)+".sav";
        return occupied.count(file) || occupied.count(file+".writing");
    }
    bool Show(Mode mode) {
        if (!painter) return false;
        open=false;
        error.clear();
        model={};
        model.mode=mode;
        if (!Scan()) return false;
        scene.Find("label_title")->style.text=labels.at(model.Title());
        scene.Find("label_b01")->style.text=labels.at(model.Primary());
        edit->SetVisible(mode==Mode::Save);
        if (mode==Mode::Save) {
            unsigned n=1;
            while (Used("Save"+std::to_string(n))) ++n;
            model.Edit("Save"+std::to_string(n));
        }
        first=0;
        open=true;
        Refresh();
        return true;
    }
    void Layout() {
        const auto r=list->rect;
        rows=std::max(0,int((r.y1-r.y0)/line));
        overlay.resize(Begin+rows);
        for (int i=0;i<rows;++i) {
            auto& row=overlay[Begin+i];
            row.kind=Kind::Label;
            row.name="save_row_"+std::to_string(i);
            row.rect={r.x0+4,r.y0+int(i*line),r.x1-4,r.y0+int((i+1)*line)};
            row.style.font=list->style.font;
            row.style.color=list->style.color;
            row.style.shadow=true;
            row.style.vertical=1;
        }
        overlay[Name].rect=edit->rect;
        auto title=scene.Find("label_title")->rect;
        overlay[Message].rect={title.x0+260,title.y0,r.x1,title.y1};
        if (open) Refresh();
    }
    int Limit() const { return std::max(0,int(model.entries.size())-rows); }
    std::string Fit(std::string value,int width) const {
        auto measure=[&](const std::string& s) {return painter->Width(list->style.font,s.c_str());};
        if (measure(value)<=width) return value;
        while (!value.empty() && measure(value+"...")>width) {
            size_t i=value.size()-1;
            while (i && (static_cast<unsigned char>(value[i])&0xc0)==0x80) --i;
            value.resize(i);
        }
        return value+"...";
    }
    void Refresh() {
        first=std::clamp(first,0,Limit());
        for (int i=0;i<rows;++i) {
            auto& row=overlay[Begin+i];
            row.visible=first+i<int(model.entries.size());
            row.style.text=row.visible?Fit(model.Name(first+i),row.rect.x1-row.rect.x0):"";
        }
        auto bar=track->rect;
        int height=std::max(0,bar.y1-bar.y0);
        int size=Limit()?std::min(height,std::max(30,height*rows/int(model.entries.size()))):height;
        int y=bar.y0+(Limit()?int((height-size)*(double(first)/Limit())):0);
        int cap=std::min(10,size/2);
        overlay[ThumbTop].rect={bar.x0,y,bar.x1,y+cap};
        overlay[ThumbBody].rect={bar.x0,y+cap,bar.x1,y+size-cap};
        overlay[ThumbBottom].rect={bar.x0,y+size-cap,bar.x1,y+size};
        for (int i=ThumbTop;i<=ThumbBottom;++i) overlay[i].visible=Limit()>0;
        scene.Find("scrollbar_up")->enabled=first>0;
        scene.Find("scrollbar_down")->enabled=first<Limit();
        scene.Find("scrollbar_down_end")->enabled=first<Limit();

        std::string message=error;
        if (model.mode==Mode::Save) {
            primary->enabled=ValidSaveSlot(model.text+".sav") && !Used(model.text);
            if (!primary->enabled && message.empty())
                message=Used(model.text)?"Choose a new name.":"Enter a valid name.";
        } else {
            primary->enabled=model.selected>=0;
            if (model.entries.empty() && message.empty()) message="No saved games.";
        }
        scene.Find("label_b01")->style.color=primary->enabled?0xffffffffu:0xff8699abu;
        auto& status=overlay[Message];
        status.style.text=Fit(message,status.rect.x1-status.rect.x0);
        status.visible=!message.empty();
        auto& label=overlay[Name];
        auto& mark=overlay[Mark];
        label.visible=model.mode==Mode::Save;
        mark.visible=false;
        if (!label.visible) return;

        auto r=edit->rect;
        auto width=[&](const std::string& s) { return int(painter->Width(label.style.font,s.c_str())); };
        auto text=model.text;
        text.insert(model.caret,"|");
        unsigned start=0;
        while (start<model.caret && width(text.substr(start,model.caret-start+1))>r.x1-r.x0)
            ++start;
        // Scroll the ASCII edit string with the caret. Ellipsizing here can
        // hide the caret when editing in the middle of a long name.
        text.erase(0,start);
        while (text.size()>model.caret-start+1 && width(text)>r.x1-r.x0) text.pop_back();
        label.style.text=std::move(text);
        if (model.anchor!=model.caret) {
            int end=std::min(r.x1,r.x0+width(label.style.text));
            mark.visible=true;
            mark.rect={r.x0,r.y0,end,r.y1};
        }
    }
    void Choose(int index) {
        if (index<0 || index>=int(model.entries.size())) return;
        error.clear();
        model.Select(index);
        if (index<first) first=index;
        if (index>=first+rows) first=index+1-rows;
        Refresh();
    }
    Result Confirm() {
        auto result=model.Accept(1);
        if (result.action==Action::None) return {};
        if (result.action==Action::Load) {
            if (IsSlot(result.name)) return result;
            model.selected=-1;
            error="Save is no longer available.";
        } else if (!ValidSaveSlot(result.name)) error="Enter a valid name.";
        else if (Used(model.text) || GetFileAttributesA(result.name.c_str())!=INVALID_FILE_ATTRIBUTES ||
                 GetFileAttributesA((result.name+".writing").c_str())!=INVALID_FILE_ATTRIBUTES) {
            occupied.insert(KeyName(result.name));
            error="Choose a new name.";
        } else return result;
        Refresh();
        return {};
    }
    void Focus(unsigned pos) {
        model.anchor=model.caret=pos;
        error.clear();
        Refresh();
    }
    void Replace(unsigned begin,unsigned end,char ch=0) {
        auto value=model.text;
        value.erase(begin,end-begin);
        if (ch) {
            if (value.size()>=64) return;
            value.insert(value.begin()+begin,ch);
            ++begin;
        }
        model.text=std::move(value);
        model.selected=-1;
        Focus(begin);
    }
    void HighlightRow(const Element* hover) {
        auto& image=overlay[Highlight];
        image.visible=false;
        for (int i=0;i<rows;++i) {
            auto& row=overlay[Begin+i];
            bool focused=row.visible && model.selected==first+i;
            if (focused) {
                image.visible=true;
                image.rect=row.rect;
                image.rect.x0=list->rect.x0;
                image.rect.x1=list->rect.x1;
            }
            row.style.color=hover==&row?0xff87d9ffu:list->style.color;
        }
    }
};

SaveLoadPanel::SaveLoadPanel():panel(std::make_unique<Data>()) {}
SaveLoadPanel::~SaveLoadPanel()=default;
bool SaveLoadPanel::Initialize(ScenePainter& painter,lua_State* L,int width,int height) {
    auto data=std::make_unique<Data>();
    if (!data->Setup(painter,L,width,height)) {
        panel->error=painter.Error().empty()?"Invalid PC file manager.":painter.Error();
        return false;
    }
    panel=std::move(data);
    return true;
}
bool SaveLoadPanel::Open(Mode mode) { return panel->Show(mode); }
bool SaveLoadPanel::Visible() const { return panel->open; }
void SaveLoadPanel::Close() { panel->open=false; }
void SaveLoadPanel::Resize(int width,int height) {
    if (!panel->painter) return;
    panel->scene.Arrange(width,height);
    panel->Layout();
}
void SaveLoadPanel::Error(std::string message) {
    panel->error=std::move(message);
    if (Visible()) panel->Refresh();
}
const std::string& SaveLoadPanel::LastError() const { return panel->error; }
const Element* SaveLoadPanel::Find(const char* name) const {
    if (!name || !*name) return nullptr;
    if (auto* item=panel->scene.Find(name)) return item;
    for (auto& row:panel->overlay) if (row.name==name) return &row;
    return nullptr;
}
const Element* SaveLoadPanel::Pick(int x,int y) const {
    auto& p=*panel;
    if (!Visible()) return nullptr;
    if (p.list->Hit(x,y)) {
        auto r=p.list->rect;
        int pos=p.model.Row(r.y0,r.y1,p.line,float(y),p.first);
        if (pos>=p.first && pos<p.first+p.rows) return &p.overlay[Data::Begin+pos-p.first];
    }
    for (auto name:{"b_01","b_03","scrollbar_up","scrollbar_down","scrollbar_down_end","edit_name"})
        if (auto* e=p.scene.Find(name);e->enabled && e->Hit(x,y)) return e;
    return nullptr;
}
void SaveLoadPanel::Scroll(int rows) {
    if (!Visible()) return;
    panel->first+=std::clamp(rows,-panel->first,panel->Limit()-panel->first);
    panel->Refresh();
}
SaveLoadPanel::Result SaveLoadPanel::Click(const Element& e,bool twice) {
    auto& p=*panel;
    if (!Visible() || !e.enabled || !e.visible) return {};
    if (&e==p.primary) return p.Confirm();
    if (&e==p.cancel) return p.model.Cancel(1);
    if (&e==p.edit) { p.model.Edit(p.model.text); p.Refresh(); return {}; }
    if (Bound(e,5,"ScrollUpButton")) Scroll(-1);
    if (Bound(e,5,"ScrollDownButton")) Scroll(1);
    if (Bound(e,5,"ScrollToBottom")) Scroll(p.Limit());
    for (int i=0;i<p.rows;++i) if (&e==&p.overlay[Data::Begin+i]) {
        p.Choose(i+p.first);
        if (twice && p.model.mode==Mode::Load) return p.Confirm();
        break;
    }
    return {};
}
SaveLoadPanel::Result SaveLoadPanel::Key(unsigned key) {
    auto& p=*panel;
    if (!Visible()) return {};
    auto& m=p.model;
    int n=int(m.entries.size());
    switch (key) {
    case VK_ESCAPE: return m.Cancel(1);
    case VK_RETURN: return p.Confirm();
    case VK_PRIOR: case VK_NEXT: case VK_UP: case VK_DOWN: {
        int delta=key==VK_PRIOR?-p.rows:key==VK_NEXT?p.rows:key==VK_UP?-1:1;
        if (n) p.Choose(m.selected<0?p.first:std::clamp(m.selected+delta,0,n-1));
        return {};
    }
    }
    if (m.mode==Mode::Load) {
        if (key==VK_HOME) p.Choose(0);
        if (key==VK_END) p.Choose(n-1);
        return {};
    }
    auto first=std::min(m.anchor,m.caret),last=std::max(m.anchor,m.caret);
    switch (key) {
    case VK_HOME: p.Focus(0); break;
    case VK_END: p.Focus(unsigned(m.text.size())); break;
    case VK_LEFT: p.Focus(first==last && first?first-1:first); break;
    case VK_RIGHT: p.Focus(first==last && last<m.text.size()?last+1:last); break;
    case VK_BACK: p.Replace(first==last && first?first-1:first,last); break;
    case VK_DELETE: p.Replace(first,first==last && last<m.text.size()?last+1:last); break;
    }
    return {};
}
void SaveLoadPanel::Character(unsigned ch) {
    auto& p=*panel;
    auto& m=p.model;
    if (!Visible() || m.mode!=Mode::Save) return;
    if (ch==1) { m.Edit(m.text); p.Refresh(); return; } // Ctrl+A
    if (ch<32) return;
    if (ch>127 || !((ch>='A' && ch<='Z') || (ch>='a' && ch<='z') ||
                    (ch>='0' && ch<='9') || ch=='_' || ch=='-')) {
        Error("Use letters, numbers, - or _.");
        return;
    }
    p.Replace(std::min(m.anchor,m.caret),std::max(m.anchor,m.caret),char(ch));
}
bool SaveLoadPanel::Draw(PrimBatcher& batch,ScenePainter& painter,const ScenePainter::State& state) {
    if (!Visible()) return true;
    panel->HighlightRow(state.hover);
    return painter.Draw(batch,panel->scene,state) && painter.Draw(batch,panel->overlay,state);
}
} // namespace Moho::ui
