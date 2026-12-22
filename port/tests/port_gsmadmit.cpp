#include "../src/moho/GameSessionManager.h"
#include "gsmadmit_fixture.h"

namespace admission {
using Event=GameSessionManager::Event;
static Player Read(const GSMPlayerData& v) {
    return {v.mUnknown10,v.mUnknown24,v.mUnknown28,v.mUnknown35,v.mUnknown2A,v.mUnknown2B};
}
static void Write(GSMPlayerData& value,const Player& p) {
    value.mUnknown10=p.id;
    value.mUnknown24=p.team;
    value.mUnknown28=p.slot;
    value.mUnknown35=p.start;
    value.mUnknown2A=p.human;
    value.mUnknown2B=p.observer;
}
struct Native {
    std::shared_ptr<GameSessionManager> s;
    GSMPlayerData candidate;
    explicit Native(Trial t) {
        GSMGameData g;
        g.mUnknown24=t.Limit();
        g.mUnknown25=t.Humans();
        g.mUnknown80=t.Starts();
        g.mUnknown154=t.Spectators();
        for (U j=0;j<t.Players();++j) {
            auto p=t.Entry(j);
            Write(g.mPlayers.emplace(p.slot,GSMPlayerData{})->second,p);
        }
        Write(candidate,t.Candidate());
        s=GameSessionManager::Create(g,candidate.mUnknown10);
        if (t.Prepare()) Check(s->PrepareJoin(g,candidate));
        if (t.Gate()) for (U j=1;j<=3;++j) {
            s->AddListener(Event::CheckPlayer,[j](const Event& e) {
                auto& request=*e.admission;
                auto p=Read(request.candidate);
                bool ok=Gate(p,request.reason,j);
                Write(request.candidate,p);
                return ok;
            });
        }
        s->AddListener(Event::PlayerAdded,[](const Event& e) {
            std::printf(" added");
            Read(*e.player).Print();
            return true;
        });
    }
    bool Enter(Trial t,U& reason) {
        return t.Direct()?s->AssignSlot(candidate,reason):s->AdmitPlayer(candidate,reason);
    }
    void Show() {
        auto copy=s->CopyGame();
        Read(candidate).Print();
        std::printf(" =%u.%d.%u",s->Active(),s->SessionState(),copy->mUnknown25);
        for (const auto& entry:copy->mPlayers) {
            std::printf(" #%u",entry.first);
            Read(entry.second).Print();
        }
    }
};
} // namespace admission
int main(int argc,char** argv) { return admission::Run<admission::Native>(argc,argv); }
