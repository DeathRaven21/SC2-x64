#include "friendfinder_native.h"

namespace friendfinder {
struct Native {
    asyncnetwork::Queue q;
    Moho::FriendFinder finder;
    explicit Native(Trial& t):finder(Services(t,q)) {}
    void Listen() { finder.SetFound(Record); }
    void Search() { finder.Search(); }
    void Clear() { finder.ClearResults(); }
    void Pump() { q.Pump(); }
    void Show() {
        std::printf(" state%u.%u.%u",unsigned(finder.Current()),finder.Index(),finder.Listed());
    }
    void Lookup(Id lobby) {
        Id out=17;
        bool ok=finder.Find(lobby,out);
        std::printf(" lookup%d.%llx",ok,Wide(out));
    }
};
} // namespace friendfinder
int main(int argc,char** argv) { return friendfinder::Run<friendfinder::Native>(argc,argv); }
