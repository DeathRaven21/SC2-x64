#include "SteamPlayerStats.h"
#include "steamstats_fixture.h"

namespace steamstats {
using namespace Moho;
static SteamProfileServices Provider() {
    SteamProfileServices host;
    host.watch=[](SteamProfileCallback& cb,Id id,bool active) {
        Watch(cb.Id(),cb.Size(),id,active);
    };
    host.appId=[] { return trial.App(); };
    host.enabled=[] { return trial.Enabled(); };
    host.hasStats=[] { return trial.Stats(); };
    host.hasUser=[] { return trial.User(); };
    host.loggedOn=[] { return trial.LoggedOn(); };
    host.currentUser=[] { return trial.UserId(); };
    host.request=Request;
    host.readInteger=ReadInt;
    host.readFloat=ReadFloat;
    host.writeInteger=WriteInt;
    host.writeFloat=WriteFloat;
    host.updateAverage=Update;
    host.store=StoreData;
    return host;
}
struct Native {
    SteamPlayerStats profile{Provider()};
    Native() {
        auto watch=Provider().watch;
        SteamProfileCallback demo(SteamProfileCallback::Stored,watch,[](const void*,bool) {});
        demo.Register();
        SteamProfileCallback result(SteamProfileCallback::Received,watch,[](const void*,bool) {});
        result.Set(trial.RequestId(33));
        result.Set(trial.RequestId(34));
        if (trial.i&1) result.Set(0);
    }
    void DescribeRow(U n) {
        const auto& e=profile.Entries().at(n);
        Describe(n,U(e.kind),e.name);
    }
    bool Ready() const { return profile.Ready(); }
    bool RequestAgain() { return profile.Request(); }
    bool Store() { return profile.Store(); }
    Id Pending() { return profile.Received().Pending(); }
    void Receive(Packet& p) { profile.Received().Run(&p); }
    void Receive(Packet& p,bool failed,Id id) { profile.Received().Run(&p,failed,id); }
    void Stored(Packet& p,bool extended) {
        if (extended) profile.Stored().Run(&p,true,0x1177551111222299ULL);
        else profile.Stored().Run(&p);
    }
    void Change() {
        profile.SetInteger(180,0x7ffffff0);
        profile.AddInteger(180,99);
        profile.AddInteger(0,-27);
        profile.SetFloat(178,-23.75f);
        profile.AddFloat(178,1.125f);
        profile.SetAverage(22,19.25f);
        profile.AddAverage(22,-2.5f,2.125f);
        profile.AddAverage(61,77.5f,1.25f);
        profile.SetFloat(181,1);
        profile.AddFloat(256,1);
        Check(profile.Integer(181)==0 && profile.Float(0xffff)==0);
    }
    void Show() {
        const auto& e=profile.Entries()[22];
        Snapshot(Ready(),Pending(),profile.Integer(180),profile.Float(178),e.count,e.seconds);
    }
};
} // namespace steamstats
int main(int argc,char** argv) { return steamstats::Run<steamstats::Native>(argc,argv); }
