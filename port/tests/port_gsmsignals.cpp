#include "../src/moho/GameSessionManager.h"
#include "gsmsignals_fixture.h"

namespace gsmtest {
using Manager=GameSessionManager;
using Event=Manager::Event;
struct Native {
    struct Lifetime {
        std::weak_ptr<const Manager::Listener> entry;
        ~Lifetime() { Check(entry.expired()); }
    } lifetime;
    Manager s;
    struct Report {
        U id;
        bool operator()(const Event& event) const {
            switch (event.kind) {
            case Event::HostResult:
            case Event::JoinResult: Heard(id,event.success,event.value);break;
            case Event::PlayerRemoved: Heard(id,event.player->mUnknown10,event.value);break;
            case Event::PlayerNotice: Heard(id,event.value);break;
            default: Heard(id);
            }
            return id!=2;
        }
    };
    static Manager::Listener Hook(U id) {
        if (id) return Report{id};
        return {};
    }
    bool Add(int key,U id) { return s.AddListener(key,Hook(id)); }
    bool Probe(int key,U id) { return s.CheckListener(key,Hook(id)); }
    std::vector<U> Copy(int key) {
        std::vector<U> out;
        auto listeners=s.Listeners(key);
        for (auto& listener:listeners) out.push_back(listener->target<Report>()->id);
        if (!listeners.empty()) {
            auto offset=U(key)%listeners.size();
            lifetime.entry=listeners[offset];
            auto next=listeners.erase(listeners.begin()+offset);
            Check(next==listeners.begin()+offset && !lifetime.entry.expired());
            Check(s.Listeners(key).size()==out.size());
            std::printf(" erase%zu",listeners.size());
            for (auto& listener:listeners) std::printf(".%u",listener->target<Report>()->id);
        }
        return out;
    }
    void PrintState() {
        std::printf(" state%d/%u/%u",s.SessionState(),U(s.Active()),s.CopyGame()->mUnknown14);
    }
    void Fire(Trial t) {
        GSMPlayerData player;
        player.mUnknown10=t.Player();
        GSMGameData game;
        game.mUnknown14=t.Value();
        if (t.Kind()==5 || t.Kind()==6) s.NotifyJoin(true,t.Value(),game,player);
        switch (t.Kind()) {
        case 0: Check(s.NotifyHost(t.Success(),t.Value()));break;
        case 1: s.NotifyJoin(t.Success(),t.Value(),game,player);break;
        case 4: Check(s.NotifyRemoved(player,t.Value()));break;
        case 5: s.NotifyState5();break;
        case 6: s.NotifyState6();break;
        case 11: Check(s.NotifyPlayer(t.Value()));break;
        case 13: s.NotifyGameEnded();break;
        }
    }
};

void Reenter() {
    Manager s;
    unsigned count=0;
    s.AddListener(13,[&](const Event&) {
        Check(s.AddListener(13,[&](const Event&) { ++count;return true; }));
        return false;
    });
    s.NotifyGameEnded();
    Check(!count);
    s.NotifyGameEnded();
    Check(count==1);
    auto gate=[](const Event&) { return false; };
    s.AddListener(12,gate);
    s.AddListener(12,[&](const Event&) { ++count;return true; });
    Check(!s.Notify(Event(12)) && count==1);
}
} // namespace gsmtest
int main(int argc,char** argv) {
    gsmtest::Reenter();
    return gsmtest::Run<gsmtest::Native>(argc,argv);
}
