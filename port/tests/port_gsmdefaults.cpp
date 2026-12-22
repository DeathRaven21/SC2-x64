#include "GameSessionManager.h"
#include "GSMConnection.h"
#include "gsmdefaults_fixture.h"

namespace gsmdefaults {
struct Native {
    void Test(Trial t) {
        GSMPlayerData source;
        source.mUnknown10=t.Player();
        source.mUnknown28=t.Slot();
        source.mUnknown40=t.Text();
        GSMGameData game;
        {
            auto pair=std::make_pair(static_cast<unsigned char>(t.Slot()),source);
            auto it=game.mPlayers.insert(pair);
            Check(it->first==t.Slot() && it->second.mUnknown40==source.mUnknown40);
        }
        source.mUnknown40.clear();
        auto session=GameSessionManager::Create(game,t.Player());
        Moho::GSMConnection link;
        if (t.Attached()) Check(link.Attach(session.get()));
        auto s=t.Text();
        U result=session->DefaultHook0C();
        session->DefaultHook6C();
        session->DefaultHook70({4,t.Player(),t.Slot(),~t.Player()});
        session->DefaultHook74({6,~t.Player(),t.Slot(),t.Player()});
        session->ReceiveText(s);
        link.ForwardText(s);
        auto& p=session->LocalPlayer();
        Check(s==t.Text() && p.mUnknown40==s);
        Show(result,p.mUnknown10,p.mUnknown28,session->SessionState(),
             session->Active(),link.IsCurrent(session.get()),U(s.size()));
        if (t.Attached()) Check(link.Detach(session.get()));
    }
};
} // namespace gsmdefaults
int main(int argc,char** argv) { return gsmdefaults::Run<gsmdefaults::Native>(argc,argv); }
