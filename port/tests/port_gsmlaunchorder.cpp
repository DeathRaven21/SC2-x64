#include "GSMLaunchOrder.h"
#include "gsmlaunchorder_fixture.h"

namespace gsmlaunchorder {
struct Native {
    std::vector<GSMPlayerData> players;
    explicit Native(Trial t):players(t.Size()) {}
    std::vector<U> Order(Trial t,U budget) {
        std::vector<GSMPlayerData*> pointers;
        for (U i=0;i<t.Size();++i) {
            players[i].mUnknown10=t.Id(i);
            players[i].mUnknown30=t.Token(i);
            pointers.push_back(&players[i]);
        }
        Moho::gsm::SortLaunchPlayers(pointers,int(budget));
        std::vector<U> result;
        for (const auto* p:pointers) result.push_back(p->mUnknown30);
        return result;
    }
};
} // namespace gsmlaunchorder
int main(int argc,char** argv) { return gsmlaunchorder::Run<gsmlaunchorder::Native>(argc,argv); }
