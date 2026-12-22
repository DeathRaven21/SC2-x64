#include "SkirmishLobby.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Moho::ui {
namespace {
using Rect=gpg::Rect2i;
using List=std::vector<Element>;
constexpr int visibleMaps=6;
std::string Number(unsigned index) { return std::to_string(index+1); }
std::string Text(const std::string& translated) {
    if (translated.compare(0,5,"<LOC ")==0) {
        auto mark=translated.find('>');
        if (mark!=std::string::npos) return translated.substr(mark+1);
    }
    return translated;
}
void Place(Element& e,int x,int y) {
    auto r=e.rect;
    e.SetRect({x,y,x+r.x1-r.x0,y+r.y1-r.y0},true);
}
int IndexAt(const List& rows,int x,int y) {
    for (unsigned i=0;i<rows.size();++i) if (rows[i].Hit(x,y)) return int(i);
    return -1;
}
const Action* Binding(const Element& e) {
    // The stock scene also has a click-outside action on many buttons.
    // Only the primary click action commits a choice.
    for (int key:{22,7}) {
        auto found=e.events.find(key);
        if (found==e.events.end()) continue;
        for (auto& a:found->second) if (a.name!="PlaySound") return &a;
    }
    return nullptr;
}
Element Label(const Element& list,std::string key,std::string title,int y,int step,unsigned color) {
    Element e;
    e.kind=Kind::Label;
    e.name=std::move(key);
    e.rect={list.rect.x0+3,y,list.rect.x1-3,y+step-1};
    e.style.font=list.style.font;
    e.style.text=Text(title);
    e.style.color=color;
    e.style.vertical=1;
    e.style.shadow=true;
    return e;
}
} // namespace

const Element* SkirmishLobby::Find(const std::string& key) const {
    for (auto* list:{&choices,&mapRows}) for (auto& e:*list) if (e.name==key) return &e;
    return scene.Find(key.c_str());
}
Element& SkirmishLobby::At(const std::string& key) const {
    auto* e=scene.Find(key.c_str());
    if (!e) throw std::runtime_error("Missing PC skirmish widget "+key);
    return *e;
}
void SkirmishLobby::Hide(const std::string& key) { At(key).SetVisible(false); }
void SkirmishLobby::Image(const std::string& key,const std::string& texture) {
    auto& box=At(key);
    box.style.textures[0]=texture;
    if (!painter.Prepare(box)) throw std::runtime_error(painter.Error());
}

bool SkirmishLobby::Load(lua_State* L,int w,int h,const std::string& id,bool withAI) {
    width=w;height=h;
    if (!painter.Load(scene,L,"frontend_skirmish",w,h)) return false;
    auto* initial=id.empty()?catalog.LastScenario({}):catalog.FindMap(id);
    if (!initial) { error="Unknown skirmish map "+id;return false; }
    auto& bottom=At("g_btm");
    if (bottom.rect.y1>h) Place(bottom,bottom.rect.x0,h-(bottom.rect.y1-bottom.rect.y0));
    At("label_title").style.text="SKIRMISH";
    for (auto key:{"g_test_ping","g_observers","g_chat","g_gametype","btn_exclusions",
                   "label_title_ping","label_title_ready","mapshot_sel","temp_lines"}) Hide(key);
    At("skirmish_bg").visible=true;
    settings=catalog.Defaults();
    settings["TeamSpawn"]="fixed";
    settings["Observers"]="None";
    for (unsigned i=0;i<seats.size();++i) {
        auto& seat=seats[i];
        seat.faction=int(i%3)+1;
        seat.start=seat.color=i;
        seat.team=int(i+1);
        seat.occupied=i<2;
        if (i==1 && withAI) seat.ai="Normal";
    }
    auto& point=cursor.emplace_back();
    point.kind=Kind::Image;
    point.style.textures[0]="/textures/ui/common/game/cursors/selectable.dds";
    if (!painter.Prepare(point)) return false;
    ChangeMap(*initial);
    return true;
}
bool SkirmishLobby::Ready() const {
    if (!map || !seats.front().occupied) return false;
    if (settings.at("Victory")=="sandbox") return true;
    for (unsigned i=1;i<seats.size();++i)
        if (seats[i].occupied && seats[i].team!=seats[0].team) return true;
    return false;
}

void SkirmishLobby::ChangeMap(const MapEntry& next) {
    map=&next;
    size_t count=map->starts.size();
    if (count<2 || count>seats.size()) throw std::runtime_error("Invalid skirmish map slot count");
    for (unsigned i=0;i<seats.size();++i) {
        if (i>=count) seats[i].occupied=false;
        seats[i].start=i;
    }
    Image("mapshot",map->mapshot);
    Image("startpos",map->minimap);
    auto& name=At("label_map");
    name.style.text=Text(map->name);
    painter.Wrap(name,1);
    auto index=unsigned(map-catalog.Maps().data());
    if (index<first || index>=first+visibleMaps)
        first=std::min(index,unsigned(catalog.Maps().size()>visibleMaps?catalog.Maps().size()-visibleMaps:0));
    Rows();
}
void SkirmishLobby::Rows() {
    Dismiss();
    Players();
    Settings();
    MapList();
    Flags();
    At("btn_launch").enabled=Ready();
}

// A row's army can occupy any numbered spawn. Only the local seat owns
// an input source unless the second, idle player is requested.
void SkirmishLobby::Players() {
    for (unsigned i=0;i<seats.size();++i) {
        auto n=Number(i),p="p"+n+"_";
        auto& group=At("g_player"+n);
        group.SetVisible(false);
        if (i>=map->starts.size()) continue;
        auto& seat=seats[i];
        if (!seat.occupied) {
            At(p+"empty_bg").visible=true;
            auto& empty=At(p+"empty");
            empty.visible=true;
            empty.style.text="Open";
            empty.rect.x0=170;
            continue;
        }
        for (auto* suffix:{"name_bg","team_bg_p","color_bg_p","faction_bg_p","name","team","color",
                           "faction","team_downarrow","color_downarrow","faction_downarrow"})
            At(p+suffix).visible=true;
        if (!i) At(p+"host").visible=true;
        else At(p+"name_downarrow").visible=true;
        auto& name=At(p+"name");
        name.rect.x0=170;
        name.style.text=!i?"Player 1":seat.ai.empty()?"Idle player":Text(catalog.AIName(seat.ai));
        At(p+"team").style.text=std::to_string(seat.team);
        Image(p+"color",At("color_dropdown_"+Number(seat.color)).style.textures[0]);
        Image(p+"faction",At("faction_dropdown_"+std::to_string(seat.faction)).style.textures[0]);
    }
}
void SkirmishLobby::Settings() {
    for (auto& item:catalog.Options()) {
        auto n=std::to_string(item.index);
        auto* label=scene.Find(("value"+n).c_str());
        if (!label || !label->visible) continue;
        for (auto& v:item.values) if (v.key==settings.at(item.key)) {
            label->style.text=Text(v.name);
            // The list uses longer localized descriptions than the small
            // value cell. The full strings remain in the dropdown.
            if (item.key=="FogOfWar") label->style.text=v.key=="none"?"None":"Explored";
            painter.Wrap(*label,1);
        }
        bool live=item.key=="Victory" || item.key=="NoRushOption" ||
                  item.key=="FogOfWar" || item.key=="TeamSpawn" || item.key=="GameSpeed";
        At("opt"+n+"_btn").enabled=live;
        At("opt"+n+"_downarrow").visible=live;
    }
}
void SkirmishLobby::MapList() {
    mapRows.clear();
    auto& list=At("lb_mapsel_dropdown");
    auto r=list.rect;
    int step=(r.y1-r.y0)/visibleMaps;
    for (unsigned i=0;i<visibleMaps && first+i<catalog.Maps().size();++i) {
        auto& entry=catalog.Maps()[first+i];
        auto row=Label(list,entry.id,entry.name,r.y0+step*i,step,&entry==map?0xffffbf5au:list.style.color);
        if (!painter.Prepare(row)) throw std::runtime_error(painter.Error());
        painter.Wrap(row,1);
        mapRows.push_back(std::move(row));
    }
    At("mapsel_scrollbar_up").enabled=first>0;
    At("mapsel_scrollbar_down").enabled=At("mapsel_scrollbar_down_end").enabled=
        first+visibleMaps<catalog.Maps().size();
}
void SkirmishLobby::Scroll(int rows) {
    Dismiss();
    first=unsigned(std::clamp(int(first)+rows,0,std::max(0,int(catalog.Maps().size())-visibleMaps)));
    MapList();
}
void SkirmishLobby::Flags() {
    auto r=At("startpos").rect;
    for (unsigned i=0;i<seats.size();++i) {
        auto key="topdown"+Number(i);
        auto& bg=At(key+"_posbg");
        bg.SetVisible(false);
        if (i>=map->starts.size()) continue;
        auto& spawn=map->starts[i];
        int x=r.x0+int(std::lround(float(r.x1-r.x0)*spawn.x/map->width));
        int y=r.y0+int(std::lround(float(r.y1-r.y0)*spawn.z/map->height));
        auto& btn=At(key+"_btn");
        auto& img=At(key+"_img");
        btn.visible=img.visible=true;
        img.rect=btn.rect={x-10,y-10,x+10,y+10};
        bg.rect={x-10,y-9,x+10,y+9};
        if (settings.at("TeamSpawn")=="random") continue;
        for (const auto& seat:seats) if (seat.occupied && seat.start==i) {
            bg.visible=true;
            Image(key+"_posbg",At("color_dropdown_"+Number(seat.color)).style.textures[0]);
            break;
        }
    }
}
void SkirmishLobby::SelectStart(unsigned start,bool right) {
    if (start>=map->starts.size()) return;
    unsigned index=0;
    if (right) {
        do ++index; while (index<seats.size() && !seats[index].occupied);
        if (index==seats.size()) return;
    }
    auto& seat=seats[index];
    for (auto& other:seats) if (other.start==start) {
        std::swap(seat.start,other.start);
        break;
    }
    settings["TeamSpawn"]="fixed";
    Rows();
}
void SkirmishLobby::ChangeColor(unsigned color) {
    auto& seat=seats[owner];
    for (auto& other:seats) if (other.color==color) {
        std::swap(seat.color,other.color);
        return;
    }
    seat.color=color;
}

void SkirmishLobby::Dismiss() {
    for (auto name:{"g_name_dropdown","g_team_dropdown","g_color_dropdown","g_faction_dropdown",
                    "option_dropdown_bg","lb_option","g_name_scrollbar"}) Hide(name);
    choices.clear();
    actions.clear();
    option=nullptr;
    menu=Dropdown::None;
}
void SkirmishLobby::Show(Dropdown type,unsigned index) {
    bool close=type==menu && index==owner;
    Dismiss();
    if (close || (type==Dropdown::Name && !index)) return;
    menu=type;
    owner=index;
    if (type==Dropdown::Option) {
        for (auto& item:catalog.Options()) if (item.index==index) option=&item;
        if (!option) { Dismiss();return; }
        auto& box=At("option_dropdown_bg");
        auto& list=At("lb_option");
        auto button=At("opt"+std::to_string(index)+"_btn").rect;
        int h=24*int(option->values.size())+16;
        int y=button.y1+h<height-20?button.y1:button.y0-h;
        box.visible=list.visible=true;
        box.rect={button.x0-30,y,button.x0+222,y+h};
        list.rect={box.rect.x0+12,y+8,box.rect.x1-12,y+h-8};
        for (auto& v:option->values) {
            auto i=unsigned(choices.size());
            actions.push_back(v.key);
            choices.push_back(Label(list,"option_"+v.key,v.name,y+8+24*i,24,
                settings.at(option->key)==v.key?0xffffbf5au:~0u));
        }
    } else {
        const char* group=type==Dropdown::Team?"g_team_dropdown":type==Dropdown::Faction?
                          "g_faction_dropdown":type==Dropdown::Color?"g_color_dropdown":"g_name_dropdown";
        auto& panel=At(group);
        panel.SetVisible(true);
        int top=At("p"+Number(index)+"_name").rect.y1-3;
        Place(panel,panel.rect.x0,std::min(top,height-10-(panel.rect.y1-panel.rect.y0)));
        if (type==Dropdown::Name) {
            Hide("g_name_scrollbar");
            auto& list=At("lb_name_dropdown");
            auto add=[&](std::string key,std::string title) {
                int i=int(actions.size());
                actions.push_back(key);
                choices.push_back(Label(list,"ai_"+key,title,list.rect.y0+24*i,24,~0u));
            };
            if (seats[index].occupied) add("Remove","Remove");
            if (index==1) add("Idle","Idle player");
            for (auto& a:catalog.AI()) if (a.key!="Custom") add(a.key,a.name);
        }
    }
    for (auto& row:choices) {
        if (!painter.Prepare(row)) throw std::runtime_error(painter.Error());
        painter.Wrap(row,1);
    }
}
void SkirmishLobby::Choice(unsigned index) {
    if (index>=actions.size()) return;
    auto key=actions[index];
    if (menu==Dropdown::Name) {
        auto& seat=seats[owner];
        seat.occupied=key!="Remove";
        seat.ai=key=="Idle" || !seat.occupied ? "" : key;
    } else if (menu==Dropdown::Option && option) settings[option->key]=key;
    Rows();
}

const Element* SkirmishLobby::Hit(int x,int y) const {
    int choice=IndexAt(choices,x,y);
    if (choice>=0) return &choices[choice];
    if (menu==Dropdown::None) {
        int row=IndexAt(mapRows,x,y);
        if (row>=0) return &mapRows[row];
    }
    auto& layers=scene.Layers();
    for (auto it=layers.rbegin();it!=layers.rend();++it) {
        auto* e=*it;
        if (!e->enabled || !e->Hit(x,y) || e->skipHit || e->kind!=Kind::Button) continue;
        bool popup=e->name.rfind("b_",0)==0 && e->name.find("_dropdown_")!=std::string::npos;
        if (popup==(menu!=Dropdown::None) && Binding(*e)) return e;
    }
    return nullptr;
}
SkirmishLobby::Result SkirmishLobby::Back() {
    if (menu==Dropdown::None) return Result::Back;
    Dismiss();
    return Result::Waiting;
}
SkirmishLobby::Result SkirmishLobby::Click(int x,int y,bool right) {
    constexpr auto none=Result::Waiting;
    if (int i=IndexAt(choices,x,y);i>=0) {
        if (right) Dismiss(); else Choice(unsigned(i));
        return none;
    }
    if (menu==Dropdown::None) {
        int i=IndexAt(mapRows,x,y);
        if (i>=0) {
            if (!right && map!=&catalog.Maps()[first+unsigned(i)]) ChangeMap(catalog.Maps()[first+unsigned(i)]);
            return none;
        }
    }
    auto* widget=Hit(x,y);
    auto* cmd=widget?Binding(*widget):nullptr;
    if (!cmd) { Dismiss();return none; }
    const auto& action=cmd->name;
    if (action=="SkirmishSelectFlag") {
        for (unsigned i=0;i<map->starts.size();++i)
            if (widget->name=="topdown"+Number(i)+"_btn") { SelectStart(i,right);break; }
        return none;
    }
    if (right) { Dismiss();return none; }
    if (action=="SkirmishLaunch" && Ready()) return Result::Launch;
    if (action=="SkirmishBack") return Back();
    if (action=="ScrollUpButton") Scroll(-1);
    else if (action=="ScrollDownButton") Scroll(1);
    else if (action=="ScrollToBottom") Scroll(int(catalog.Maps().size()));
    else if (!cmd->argument.empty()) {
        unsigned number=unsigned(std::stoul(cmd->argument));
        if (number==0 || number>10) return none;
        unsigned index=number-1;
        if (action=="SkirmishShowGameOption") Show(Dropdown::Option,number);
        else if (action=="SkirmishFactionSelect" && menu==Dropdown::Faction && number<=4) {
            seats[owner].faction=int(number);
            Rows();
        } else if (action=="SkirmishColorSelect" && menu==Dropdown::Color) {
            ChangeColor(index);
            Rows();
        } else if (action=="SkirmishTeamSelect" && menu==Dropdown::Team && number<=8) {
            seats[owner].team=int(number);
            Rows();
        } else if (index<map->starts.size()) {
            if (action=="SkirmishFactionToggle") Show(Dropdown::Faction,index);
            if (action=="SkirmishColorToggle") Show(Dropdown::Color,index);
            if (action=="SkirmishTeamToggle") Show(Dropdown::Team,index);
            if (action=="SkirmishAIToggle") Show(Dropdown::Name,index);
        }
    }
    return none;
}
bool SkirmishLobby::Draw(PrimBatcher& batch,int x,int y,bool down) {
    const auto* hover=Hit(x,y);
    auto* pressed=down?hover:nullptr;
    ScenePainter::State state{width,height,hover,pressed,{}};
    if (!painter.Draw(batch,scene,state)) return false;
    auto draw=[&](List& rows) {
        for (auto& row:rows) {
            bool selected=row.name==map->id ||
                          (option && row.name=="option_"+settings.at(option->key));
            row.style.color=&row==hover?0xff92d9ffu:selected?0xffffbf5au:0xffe4eaf8u;
        }
        return rows.empty() || painter.Draw(batch,rows,state);
    };
    if (!draw(mapRows) || !draw(choices)) return false;
    if (x<0 || y<0 || x>=width || y>=height) return true;
    cursor.front().rect={x-2,y-2,x+30,y+30};
    return painter.Draw(batch,cursor,state);
}
} // namespace Moho::ui
