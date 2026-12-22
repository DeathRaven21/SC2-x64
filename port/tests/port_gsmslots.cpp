#include "../src/moho/GameSessionManager.h"
#include "gsmslots_fixture.h"

namespace gsmslots {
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
    explicit Native(Input t) {
        GSMGameData g;
        g.mUnknown25=t.Humans();
        g.mUnknown28=t.Mask();
        g.mUnknown40=0x12340000u+t.LastSlot();
        g.mUnknown80=t.Starts();
        for (U j=0;j<t.Count();++j) {
            auto p=t.Entry(j);
            Write(g.mPlayers.emplace(p.slot,GSMPlayerData{})->second,p);
        }
        Write(candidate,t.Candidate());
        s=GameSessionManager::Create(g,t.Local());
        if (t.Guest()) {
            GSMPlayerData me;
            me.mUnknown10=t.Local();
            Check(s->PrepareJoin(g,me));
        }
        auto actions=std::make_shared<GameSessionManager::Transport>();
        actions->publish=[](const auto& v) {
            std::printf(" p%x.%u.%zu",v.mUnknown28,v.mUnknown25,v.mPlayers.size());
        };
        actions->remove=[](const auto& p,U r) { std::printf(" x%u",r); Read(p).Print(); };
        actions->trimPlayers=[](const auto& p) { std::printf(" t%u",p.mUnknown10); };
        s->SetTransport(actions);
        for (U j=0;j<2;++j) s->AddListener(2,[j](const Event& event) {
            std::printf(" a%u.%s",j,event.player->mUnknown40.c_str());
            Read(*event.player).Print();
            return true;
        });
    }
    bool Do(Input t,U& reason) {
        switch (t.Mode()) {
            case 0: return s->SetSlotBit(t.Slot());
            case 1: return s->UpdateSlotMask(t.Slot(),reason);
            case 2: return s->InsertPlayer(candidate,reason);
            case 3: return s->RemovePlayer(candidate,reason);
            case 4: return s->TrimPlayers();
            case 5: return s->RequestTrim();
            default: s->FillAIPlayers(); return true;
        }
    }
    void Show() {
        auto g=s->CopyGame();
        Read(candidate).Print();
        auto copy=candidate;
        for (Byte index:{0,1,2,4,7,19}) {
            std::printf(" r%u",unsigned(s->ReadSlot(index,copy)));
            Read(copy).Print();
        }
        std::printf(" =%x.%u.%zu",g->mUnknown28,g->mUnknown25,g->mPlayers.size());
        for (const auto& pair:g->mPlayers) {
            std::printf(" #%u.%s",pair.first,pair.second.mUnknown40.c_str());
            Read(pair.second).Print();
        }
    }
};
} // namespace gsmslots
int main(int argc,char** argv) { return gsmslots::RunAll<gsmslots::Native>(argc,argv); }
