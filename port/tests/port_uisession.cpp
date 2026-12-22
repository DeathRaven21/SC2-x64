#include "../src/moho/UISessionLua.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/UserResearch.h"
#include "../src/moho/UserOrder.h"
#include "../src/moho/ScriptState.h"
#include "uisession_fixture.h"
#include "client_fixture.h"
extern "C" {
#include <lua.h>
}

namespace uisession {
using namespace Moho;
struct Native final : IMessageReceiver {
    CClientManagerImpl manager{1,1,false};
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserArmyContext player{0};
    UserArmy army[6];
    LuaInitGroups groups;
    UISessionBindings bindings{groups,orders};
    ScriptState vm;
    Native() {
        manager.AddLocal("local",0,42,0);
        manager.Register(0,31,*this);
        orders.player=&player;
        for (U id:ids) {
            SSTICommandConstantData data;
            data.mId=int(id);
            db.Create(data,false,0).mVariable.mUnknown64=37;
        }
        for (auto* form=groups.user.First();form;form=form->Next())
            std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
        groups.user.Apply(vm.Get());
    }
    void Receive(CMessage& message,CMessageDispatcher&) override {
        clients::Packet(message.Data(),message.Size());
    }
    void Fill(U k,Trial t) {
        player.armies[k]=t.Live(k)?&army[k]:nullptr;
        auto& c=army[k].mConstant;
        auto& v=army[k].mVariable;
        c.mArmyName=t.Name(k);
        c.mPlayerName=t.Name(k+1);
        c.mCivilian=t.Mix(k)&1;
        v.mPlayerColor=t.Mix(k+1);
        v.mArmyColor=t.Mix(k+2);
        v.mPersonality=t.Personality(k);
        v.mFaction=int(t.Mix(k)%6)-1;
        v.mUnknown10F=(t.Mix(k)>>2)&1;
        v.mUnknown160=(t.Mix(k)>>3)&1;
        v.mSetC0.mFirstWord=t.i%3;
        v.mSetC0.mWords.resize((t.i+k)%4,0);
        for (U n=0;n<v.mSetC0.mWords.size();++n) v.mSetC0.mWords[n]=t.Mask(k,n);
    }
    void Counts() {
        for (U id:ids) std::printf(" %d",db.Find(id)->Count());
    }
    std::string Run(Trial t) {
        if (t.i==1) RegisterUISessionLua(vm.Get(),orders);
        view.army=t.Focus();
        player.armies.resize(t.Slots());
        for (U k=0;k<t.Slots();++k) Fill(k,t);
        manager.mGameSpeed=t.Speed();
        manager.Client(0)->mSpeedLimit=t.Limit();
        driver.mBeat=t.i;
        driver.mPendingSince=1;
        auto* L=vm.Get();
        Check(!vm.Run(t.Script(),"@fixture") && !lua_gettop(L));
        Counts();
        send.Advance(1);
        manager.DispatchBeat(t.i+1);
        db.Advance(t.i+1);
        Counts();
        lua_getglobal(L,"result");
        auto text=std::string(lua_tostring(L,-1));
        lua_pop(L,1);
        return text;
    }
};
} // namespace uisession
int main(int argc,char** argv) { return uisession::Cases<uisession::Native>(argc,argv); }