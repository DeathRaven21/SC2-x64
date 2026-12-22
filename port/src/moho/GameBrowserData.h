#pragma once
#include "GSMGameData.h"
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

namespace Moho {
class GameBrowser;
namespace ui { struct Element; class Scene; }

// Browser results arrive independently for the two tabs. A change to a
// background tab stays pending until that tab is shown.
struct GameBrowserData {
    ~GameBrowserData();
    using Id=std::uint64_t;
    struct Game {
        Game()=default;
        Game(const Game&);                                                      // 0xc4f180
        Game& operator=(const Game&);                                           // 0xc548d0
        std::int64_t ticks=0;
        GSMGameData settings;
        bool locked=false;
        unsigned char unknown1C1=0;
        Id id=0;
    };
    using List=std::vector<Game>;
    using Listings=std::map<Id,Game>;
    struct Row {                                                              // 0xc4cf00
        Id id=0;
        ui::Element *button=nullptr,*lock=nullptr,*name=nullptr,*map=nullptr;
        ui::Element *players=nullptr,*gameType=nullptr,*ping=nullptr;
        int index=-1;
    };

    ui::Scene* scene=nullptr;
    ui::Element *scrollbar=nullptr,*passwordGroup=nullptr,*passwordEdit=nullptr;
    std::string password,search;
    int scroll=0,maximum=0,friendMaximum=0,mode=0,tab=0,filter=0;
    std::array<Row,13> rows;
    int selected=-1;
    bool initialized=false;
    ui::Element* playersOnline=nullptr;
    bool unknown274=false;
    std::array<Listings,2> games;
    std::array<bool,4> ascending{true,false,false,false};
    int sort=0,previousSort=0;
    std::array<ui::Element*,4> arrows{};
    int status=0;
    unsigned reason=0;
    std::recursive_mutex mutex;
    std::array<bool,2> changed{};
    std::map<std::string,std::string> maps;
    std::function<std::int64_t()> clock;

    unsigned FilterType() const { return filter==1?2:filter==2?3:1; }           // 0xc4e680
    bool Receive(bool second,const GSMGameData&);                              // 0xc4e3b0,0xc4e6a0
    std::function<void(const GSMGameData&)> Receiver(bool second);
    Game& GetGame(bool second,Id);                                              // 0xc527a0
    void JoinResult(bool,unsigned);                                             // 0xc4e880
    static void Insert(List&,std::size_t index,const Game&);                   // 0xc53280
    std::string MapName(const char*) const;                                    // 0xc4ed30
    void SetSort(int column) { previousSort=sort;sort=column; }                // 0xc4fb70
    void Order(List&,int budget) const;                                        // 0xc54580
protected:
    // Creation and release are owner-thread operations. Worker callbacks hold
    // this lock throughout delivery, including the lifetime check.
    struct CallbackTarget {
        std::recursive_mutex mutex;
        GameBrowserData* data=nullptr;
        GameBrowser* menu=nullptr;
    };
    std::weak_ptr<CallbackTarget> Target(GameBrowser* menu=nullptr);
    void ReleaseCallbacks();
private:
    std::shared_ptr<CallbackTarget> callbacks;
    std::int64_t Now() const;
    static void CheckSize(const Listings&);
};
} // namespace Moho