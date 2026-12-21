#pragma once
#include "SkirmishSetup.h"
#include "UISceneDraw.h"
#include <array>

namespace Moho::ui {

// A local skirmish has a single human, plus simulated or idle opponents.
// Lobby indices are zero-based except for the script's faction and team.
class SkirmishLobby {
public:
    struct Seat {
        int faction=1,team=1;
        unsigned color=0,start=0;
        std::string ai;
        bool occupied=false;
    };
    enum class Result { Waiting,Launch,Back };
    SkirmishLobby(ScenePainter& paint,const SkirmishSetup& setup)
        : painter(paint),catalog(setup) {}
    bool Load(lua_State*,int w,int h,const std::string& mapId,bool withAI);
    Result Click(int x,int y,bool right=false);
    void Scroll(int rows);
    Result Back();
    bool Draw(PrimBatcher&,int x,int y,bool down);
    const Element* Find(const std::string& key) const;
    const Element* Pick(int x,int y) const { return Hit(x,y); }
    const SkirmishSetup::Map& Map() const { return *map; }
    const auto& Seats() const { return seats; }
    const auto& Options() const { return settings; }
    const std::string& Error() const { return error.empty()?painter.Error():error; }
    bool Ready() const;
private:
    using MapEntry=SkirmishSetup::Map;
    enum class Dropdown { None,Name,Faction,Color,Team,Option };
    ScenePainter& painter;
    const SkirmishSetup& catalog;
    const MapEntry* map=nullptr;
    std::array<Seat,8> seats{};
    SkirmishSetup::Settings settings;
    Scene scene;
    std::vector<Element> mapRows,choices;
    std::vector<Element> cursor;
    Dropdown menu=Dropdown::None;
    unsigned owner=0,first=0;
    const SkirmishSetup::Option* option=nullptr;
    std::vector<std::string> actions;
    int width=0,height=0;
    std::string error;
    Element& At(const std::string&) const;
    void Hide(const std::string&);
    void Image(const std::string&,const std::string&);
    void ChangeMap(const MapEntry&);
    void Rows();
    void Players();
    void Settings();
    void MapList();
    void Dismiss();
    void Show(Dropdown,unsigned index);
    void Flags();
    void Choice(unsigned);
    void SelectStart(unsigned,bool right);
    void ChangeColor(unsigned);
    const Element* Hit(int x,int y) const;
};
} // namespace Moho::ui
