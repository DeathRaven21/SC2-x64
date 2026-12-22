#include "GameBrowser.h"
#include "GSMDataCopy.h"
#include "GameSort.h"
#include "SimVectorCount.h"
#include "gpg/ByteString.h"

namespace Moho {
GameBrowserData::Game::Game(const Game& other) { *this=other; }
GameBrowserData::Game& GameBrowserData::Game::operator=(const Game& other) {
    ticks=other.ticks;
    gsm::AssignGame(settings,other.settings);
    locked=other.locked;
    unknown1C1=other.unknown1C1;
    id=other.id;
    return *this;
}

void GameBrowserData::Insert(List& list,std::size_t index,const Game& entry) {
    if (list.size()==list.capacity()) {
        auto capacity=SimVectorAppendCapacity<0x1d0>(list.size());
        Game copy=entry;
        list.reserve(capacity);
        list.insert(list.begin()+index,copy);
    } else {
        list.insert(list.begin()+index,entry);
    }
}

std::string GameBrowserData::MapName(const char* id) const {
    auto it=maps.find(id);
    return it==maps.end()?" ":it->second;
}

namespace {
struct BrowserOrder {
    const GameBrowserData& browser;

    gpg::ByteString Key(int column,const GSMGameData& item) const {
        gpg::ByteString result;
        if (!column) result.Assign(item.mUnknown84.c_str());                    // 0xc4ee20
        else if (column==1) result.Assign(browser.MapName(item.mUnknown48.c_str()).c_str()); // 0xc4f210
        else result.Assign(item.mVictory.c_str());                              // 0xc4f600
        result.Lower();
        return result;
    }

    bool operator()(const GameBrowserData::Game& a,const GameBrowserData::Game& b) const {
        int column=browser.sort;
        for (;;) {
            const bool up=browser.ascending[column];
            const bool secondary=column!=browser.previousSort && unsigned(browser.previousSort)<4;
            if (column==2) {                                                    // 0xc4f960
                auto x=a.settings.mUnknown25,y=b.settings.mUnknown25;
                if (x!=y || !secondary) return up?x<y:x>y;
            } else {
                auto x=Key(column,a.settings),y=Key(column,b.settings);
                if (!secondary || !gpg::ByteString::Equal(x.Data(),y.Data())) return up?x<y:y<x;
            }
            column=browser.previousSort;
        }
    }
};
constexpr const char* rising="/textures/ui/common/pc/frontend/common/arr_01_up_u.dds";
constexpr const char* falling="/textures/ui/common/pc/frontend/common/arr_01_dn_u.dds";
} // namespace

void GameBrowserData::Order(List& list,int budget) const {
    if (unsigned(sort)<4) GameSort(list.begin(),list.end(),budget,BrowserOrder{*this});
}

void GameBrowser::SortGames(List& list) {
    if (unsigned(sort)>=4) return;
    if (auto* image=arrows[sort]) {
        image->SetVisible(true);
        auto* name=ascending[sort]?rising:falling;
        if (host.setImage) host.setImage(*image,name);
        else image->style.image.SetTexture(*image,nullptr,name);
    }
    Order(list,int(list.size()));
}

void GameBrowser::Collect(List& list) {
    std::lock_guard lock(mutex);
    for (const auto& pair:games[tab==1]) Insert(list,list.size(),pair.second);
    for (auto* arrow:arrows) if (arrow) arrow->SetVisible(false);
    SortGames(list);
}
} // namespace Moho