#include "GameFinder.h"
#include "asyncnetwork_native.h"
#include "gamefinder_fixture.h"
#include "gpg/Log.h"

namespace gamefinder {
using namespace Moho;
void Record(const GSMGameData& game) {
    Listing{Id(game.mId),Id(game.mUnknown08),game.mUnknown38,game.mUnknown84,
            game.mUnknown48,game.mUnknown64,game.mVictory,game.mUnknown100,
            game.mUnknown11C,game.mUnknown138,game.mUnknown180,game.mUnitCap,
            game.mUnknownD4,game.mUnknown24,game.mUnknown25,game.mUnknown1A0,
            game.mUnknownD0,game.mUnknown154,game.mUnknown17C,game.mUnknown19C,
            game.mUnknown1A5,game.mUnknown1B7,game.mUnknown1A8,game.mUnknown1AC,
            game.mUnknown1B0}.Print();
}
struct Native : gpg::LogTarget {
    Trial& t;
    asyncnetwork::Queue q;
    U tick=0;
    GameFinder finder;
    GameFinder::Services Services() {
        GameFinder::Services s;
        s.worker=q.Services();
        s.watchData=[](auto&,bool active) { Data(active); };
        s.watchList=[](auto&,Id id,bool active) { List(id,active); };
        s.stringFilter=[](const auto& key,const auto& value,int cmp) { Filter(key.c_str(),value.c_str(),cmp); };
        s.numericFilter=[](const auto& key,int value,int cmp) { Numeric(key.c_str(),value,cmp); };
        s.nearFilter=[](const auto& key,int value) { Near(key.c_str(),value); };
        s.resultLimit=Limit;
        s.distance=Distance;
        s.localUser=[this] { return t.user(); };
        s.allowMultiplayer=[this] { return t.enabled(); };
        s.findMismatchedBuilds=[this] { return t.mismatch(); };
        s.request=[this] { return t.ticket(); };
        s.runCallbacks=[this] {
            std::printf(" step");
            Check(++tick<20);
            if (tick==1) finder.ListResult(t.ticket()+1,777,true);
            if (tick==1+t.i%3) {
                if (t.failed() || t.i%2) finder.ListResult(t.ticket(),t.count(),t.failed());
                else finder.ListResult(t.count());
            }
        };
        s.at=[this](U index) { return t.at(index); };
        s.data=[this](Id id,const char* key) { return t.data(id,key); };
        s.requestData=RequestData;
        return s;
    }
    explicit Native(Trial& trial):t(trial),finder(Services()) {
        gpg::GetLogBuffer()->AddTarget(this);
        finder.SetDone(Done);
    }
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::printf(" [%s]",text.c_str());
    }
    bool Valid(Id id) { return IsValidSteamId(id); }
    void Terms(const std::vector<std::string>& terms) {
        finder.SetTerms(terms);
        Check(finder.Terms()==terms);
    }
    void FilterSet() {
        finder.StringFilter("Unused","drop");
        for (auto key:{"A","Z","B","C","D","E","Y","X","W","V"})
            finder.StringFilter(key,"drop");
        finder.ClearFilters();
        Check(finder.Terms().empty());
        finder.StringFilter("Name","first");
        finder.NumericFilter("SlotsInUse",int(t.i%5),-2);
        finder.NearFilter("Avg",int(t.i+19));
        finder.StringFilter("Name","second");
        {
            GameFinder detached(GameFinder::Services{});
            GameFinder attached(Services());
        }
        auto key=TextKey(t.i);
        auto value=TextValue(t.i);
        switch (t.i%3) {
        case 0: finder.StringFilter(key,value);break;
        case 1: finder.NumericFilter(key,int(t.i+12),-2);break;
        case 2: finder.NearFilter(key,int(t.i+12));break;
        }
        key.assign("changed");
        value.assign("changed");
    }
    void Listen() { finder.SetFound(Record); }
    void Search() { finder.Search(t.flags(),t.distance()); }
    void Pump() { q.Pump(); }
    void Cancel() { finder.Stop(); }
    void Show() { State(unsigned(finder.Current()),finder.Active(),finder.Listed(),finder.Pending(),finder.CurrentRequest()); }
    void Update(Id lobby,Id member) { finder.DataUpdate(lobby,member); }
    void Lookup(Id lobby) {
        Id out=17;
        bool ok=finder.Find(lobby,out);
        std::printf(" lookup%d.%llx",ok,Wide(out));
    }
    void Clear() {
        if (t.i%2) finder.StringFilter("leftover","release");
        GameFinder temporary(Services());
        finder.ClearFilters();
        finder.ClearResults();
    }
};
} // namespace gamefinder
int main(int argc,char** argv) {
    return gamefinder::Run<gamefinder::Native>(argc,argv);
}
