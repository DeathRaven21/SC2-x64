#include "GameBrowser.h"
#include "SimVectorCount.h"
#include "browsersort_fixture.h"
#include <algorithm>

namespace browsersort {
using namespace Moho;
struct Native {
    GameBrowserHost host;
    GameBrowser browser{host};
    GameBrowser::List list;
    ui::Element arrows[4];
    std::string image;
    Native() {
        browser.tab=Tab();
        browser.sort=Previous();
        browser.SetSort(Column());
        for (U i=0;i<4;++i) {
            browser.ascending[i]=Up(i);
            arrows[i].visible=Method()==0;
            browser.arrows[i]=arrows+i;
        }
        for (U i=0;i<5;++i) browser.maps.emplace(keys[i],labels[i]);
        Check(browser.MapName("missing")==" ");
        host.setImage=[&](ui::Element& target,const char* name) {
            Check(&target==arrows+Column());image=name;
        };
        browser.clock=[] { return 0; };
    }
    void Add(U i) {
        GameBrowser::Game entry;
        auto& game=entry.settings;
        entry.id=game.mUnknown38=i;
        game.mUnknown84=Name(i);
        game.mUnknown48=Map(i);
        game.mVictory=Victory(i);
        game.mUnknown25=Players(i);
        U bits=Bits(i);std::memcpy(&game.mUnknown1B0,&bits,4);
        if (Method()==0) browser.Receive(Tab()==1,game);
        else {
            std::size_t index=Method()==4?Seed(i)%(i+1):i;
            browser.Insert(list,index,entry);
        }
    }
    void Sort() {
        if (!Method()) {
            browser.Collect(list);
            const auto& games=browser.games[Tab()==1];
            if (!games.empty()) {
                auto copy=*games.begin();
                Check(copy.first==copy.second.id);
            }
        }
        else if (Method()==1 || Method()==4) browser.SortGames(list);
        else browser.Order(list,Method()==2?0:Method()==3?1:int(list.size()));
    }
    void Show() {
        U visible=0;
        for (U i=0;i<4;++i) if (arrows[i].visible) visible|=1u<<i;
        View(visible,image,U(list.size()),U(list.capacity()));
        for (auto& entry:list) {
            auto& game=entry.settings;
            U bits;
            std::memcpy(&bits,&game.mUnknown1B0,4);
            Check(entry.id==game.mUnknown38);
            Item(U(entry.id),game.mUnknown84.c_str(),game.mUnknown48.c_str(),game.mVictory.c_str(),
                 game.mUnknown25,bits);
        }
    }
    void Shift() { std::copy_backward(list.begin(),list.end()-1,list.end()); }
};
} // namespace browsersort
int main(int argc,char** argv) {
    try {
        Moho::SimVectorAppendCapacity<0x1d0>(0x8d3dcb);
        return 3;
    } catch (const std::length_error& e) {
        browsersort::Check(!std::strcmp(e.what(),"vector<T> too long"));
    }
    return browsersort::Run<browsersort::Native>(argc,argv);
}