#include "GameApplicationTrace.h"
#include "gameapplicationsites_fixture.h"
#include <iterator>

namespace appsites {
struct Native {
    Moho::GameApplicationSites::List ids;
    static void Verify() {}
    void Push(U id) { ids.push_back(id); }
    void Copy(U at,const Native& source,U first,U last,bool) {
        ids.insert(std::next(ids.begin(),at),std::next(source.ids.begin(),first),
                   std::next(source.ids.begin(),last));
    }
    void Dump() const {
        Show(U(ids.size()));
        for (auto id:ids) Show(id);
    }
};
} // namespace appsites

int main(int argc,char** argv) { return appsites::Run<appsites::Native>(argc,argv); }
