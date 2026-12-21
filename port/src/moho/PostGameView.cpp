#include "PostGameView.h"
#include "DoScript.h"
#include "GameColors.h"
#include "Localization.h"
#include <algorithm>
#include <cstdio>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
using Tab=PostGameView::Tab;
constexpr const char* names[]={"summary","units","resources","research"};
constexpr const char* prefixes[]={"_","_un_","_re_","_ra_"};
constexpr unsigned counts[]={0,5,5,4};
struct Stack {
    lua_State* L;
    int n=lua_gettop(L);
    ~Stack() { lua_settop(L,n); }
};
std::string Translate(lua_State* L,const char* value) {
    std::string s=LOC(L,value);
    if (s.compare(0,5,"<LOC ")==0) {
        auto end=s.find('>');
        if (end!=std::string::npos) s.erase(0,end+1);
    }
    return s;
}
std::string PC(std::string s) {
    auto pos=s.find("360/hd");
    if (pos!=std::string::npos) s.replace(pos,6,"pc/frontend");
    return s;
}
} // namespace

Element& PostGameView::At(const std::string& key) const {
    auto* e=scene.Find(key.c_str());
    if (!e) throw std::runtime_error("Missing PC summary control "+key);
    return *e;
}

void PostGameView::Tables() {
    Stack stack{state};
    lua_newtable(state);
    LuaReference env(state,-1);
    if (!DoScript(state,"/lua/ui/ui_strings.lua",&env)) throw std::runtime_error("PC summary strings");
    lua_getfield(state,-1,"ui_strings");
    if (!lua_istable(state,-1)) throw std::runtime_error("Missing ui_strings");
    for (const char* group:{"Summary_Menu","multiplayer_over"}) {
        lua_getfield(state,-1,group);
        if (!lua_istable(state,-1)) throw std::runtime_error(group);
        lua_pushnil(state);
        while (lua_next(state,-2)) {
            if (lua_type(state,-2)==LUA_TSTRING && lua_type(state,-1)==LUA_TSTRING)
                words[lua_tostring(state,-2)]=Translate(state,lua_tostring(state,-1));
            lua_pop(state,1);
        }
        lua_pop(state,1);
    }

    // 0xca7d80 takes the selected palette entry's ui_flag. Match the
    // captured color within its faction so the lobby can be discarded.
    auto& colors=GetGameColors().Environment();
    auto* L=colors.State();
    Stack palette{L};
    colors.Push();
    for (const char* key:{"GameColors","FactionColors"}) {
        lua_getfield(L,-1,key);
        if (!lua_istable(L,-1)) throw std::runtime_error("Missing faction palette");
    }
    for (int faction=0;faction<3;++faction) {
        lua_rawgeti(L,-1,faction+1);
        if (lua_istable(L,-1)) {
            int n=int(lua_objlen(L,-1));
            for (int i=1;i<=n;++i) {
                lua_rawgeti(L,-1,i);
                if (lua_istable(L,-1)) {
                    lua_getfield(L,-1,"ui_flag");
                    if (auto* path=lua_tostring(L,-1))
                        flags[{faction,GetGameColors().Primary(i-1,faction)}]=PC(path);
                    lua_pop(L,1);
                }
                lua_pop(L,1);
            }
        }
        lua_pop(L,1);
    }
}

bool PostGameView::Load(int w,int h) {
    Close();
    error.clear();
    words.clear();
    flags.clear();
    defaults.clear();
    width=w;
    height=h;
    if (!painter.Load(scene,state,"frontend_summary_mp",w,h)) return false;
    try {
        Tables();
        // Keep the two buttons in the viewport. The group also contains
        // empty trailing space that would push Replay onto the map at 720p.
        int lower=std::max(At("btn_savereplay").rect.y1,At("btn_quit").rect.y1);
        if (lower>h) {
            auto& bottom=At("g_btm");
            auto r=bottom.rect;
            bottom.SetRect({r.x0,r.y0+h-lower,r.x1,r.y1+h-lower},true);
        }
        for (auto key:{"temp_lines","g_chat","btn_leaderboards","avatar_overlay","label_number"})
            At(key).SetVisible(false);
        At("label_title").style.text=words.at("multiplayer_summary");
        for (auto name:{"label_l_score","label_r_score"}) At(name).style.text=words.at("label_score");
        unsigned k=0;
        for (unsigned t=1;t<4;++t) for (unsigned j=1;j<=counts[t];++j) {
            auto key="label"+std::string(prefixes[t])+std::to_string(j);
            At(key).style.text=words.at(PostGameReport::Keys[k++]);
        }
        for (auto* e:scene.Layers()) if (e->kind==Kind::Label) defaults[e]=e->style.color;
    } catch (const std::exception& e) { error=e.what();return false; }
    return true;
}

void PostGameView::Image(const std::string& key,const std::string& path) {
    auto& e=At(key);
    e.style.textures[0]=path;
    if (!path.empty() && !painter.Prepare(e)) throw std::runtime_error(painter.Error());
}

void PostGameView::Row(const PostGameReport::Player& p,const std::string& prefix) {
    At(prefix+"name").style.text=p.name;
    At(prefix+"team").style.text=p.team==-1?" ":std::to_string(p.team);
    Image(prefix+"faction",std::string("/textures/ui/common/pc/frontend/skirmish/faction_")+
                           p.FactionName()+".dds");
    auto it=flags.find({p.faction,p.color});
    Image(prefix+"teamcolor",it==flags.end()?"":it->second);
}

bool PostGameView::Open(const PostGameReport& report,bool allowReplay) {
    Close();
    error.clear();
    if (report.players.empty() || report.players.size()>8) { error="Expected 1 to 8 armies";return false; }
    try {
        for (auto& pair:defaults) pair.first->style.color=pair.second;
        At("btn_savereplay").enabled=allowReplay;
        if (!allowReplay) At("label_savereplay").style.color=0xff858585;
        At("label_mapname").style.text=Translate(state,report.mapName.c_str());
        Image("map_image",report.mapshot);
        double seconds=double(report.ticks)*.1;
        int h=int(seconds/3600.),m=int(seconds/60.)%60;
        char buffer[64];
        std::snprintf(buffer,sizeof buffer," > %02d:%02d:%02.0f",h,m,seconds-h*3600-m*60);
        At("label_matchtime").style.text=words.at("match_time")+buffer;
        // The local session has no chat. Keep its interactive controls
        // hidden and use the vacant heading for the player's match result.
        auto& status=At("label_title_chat");
        status.visible=true;
        status.style.text=words.at(report.victory?"victory":"defeated");
        At("label_gamertag").style.text.clear();
        winners=losers=0;
        unsigned pos=0;
        for (auto& p:report.players) {
            if (p.army==report.localArmy) At("label_gamertag").style.text=p.name;
            auto index=p.won?1+winners++:8+losers++;
            if (index<=(p.won?7u:14u)) {
                auto prefix="p"+std::to_string(index)+"_";
                Row(p,prefix);
                At(prefix+"score").style.fill=p.fill;
                At(prefix+"score_val").style.text=std::to_string(p.score);
            }
            unsigned k=0;
            ++pos;
            for (unsigned t=1;t<4;++t) {
                auto prefix="p"+std::to_string(pos)+prefixes[t];
                Row(p,prefix);
                for (unsigned j=1;j<=counts[t];++j,++k) {
                    auto& cell=At(prefix+std::to_string(j)).style;
                    cell.text=p.values[k];
                    if ((p.leaders>>k)&1) cell.color=painter.Color("top_score_color",0xffffcc55u);
                }
            }
        }
        shown=true;
        Select(Tab::Summary);
        return true;
    } catch (const std::exception& e) { Close();error=e.what();return false; }
}

void PostGameView::Select(Tab tab) {
    unsigned t=unsigned(tab);
    if (!shown || t>=4) return;
    section=tab;
    for (unsigned j=0;j<4;++j) {
        At("rb_"+std::string(names[j])).checked=j==t;
        At("g_"+std::string(names[j])).SetVisible(j==t);
    }
    for (unsigned i=1;i<=(t?8u:14u);++i) {
        auto id=std::to_string(i);
        bool used=t?i<=winners+losers:(i<=7?i<=winners:i-7<=losers);
        auto key="g"+std::string(prefixes[t])+"player"+id;
        At(key).SetVisible(used);
        if (used) {
            auto prefix="p"+id+prefixes[t];
            At(prefix+"mic").visible=false;
            At(prefix+"mic_muted").visible=false;
            if (!t) At(prefix+"select").SetVisible(false);
        }
    }
}

const Element* PostGameView::Hit(int x,int y) const {
    if (!shown) return nullptr;
    auto& layers=scene.Layers();
    for (auto it=layers.rbegin();it!=layers.rend();++it) {
        auto* e=*it;
        if ((e->kind==Kind::Button || e->kind==Kind::Toggle) && e->enabled && !e->skipHit && e->Hit(x,y))
            return e;
    }
    return nullptr;
}

PostGameView::Action PostGameView::Click(int x,int y) {
    if (auto* e=Hit(x,y)) {
        // Replay is a PC release action. The tabs and Exit are clicks.
        for (int slot:{22,7}) {
            auto it=e->events.find(slot);
            if (it==e->events.end()) continue;
            for (auto& action:it->second) {
                if (action.name=="QuitToMenu") return Action::QuitToMenu;
                if (action.name=="SaveReplay") return Action::SaveReplay;
                if (action.name=="SwitchCategory") {
                    for (unsigned i=0;i<4;++i) if (e->name=="rb_"+std::string(names[i])) Select(Tab(i));
                }
            }
        }
    }
    return Action::None;
}

bool PostGameView::Draw(PrimBatcher& batch,int x,int y,bool down) {
    if (!shown) return true;
    auto* over=Hit(x,y);
    return painter.Draw(batch,scene,{width,height,over,down?over:nullptr,{}});
}
} // namespace Moho::ui
