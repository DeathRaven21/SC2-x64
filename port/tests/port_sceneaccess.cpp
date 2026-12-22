#include "sceneaccess_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/DebugDraw.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/RangeOverlayLua.h"
#include "../src/moho/SceneTerrain.h"
#include "../src/moho/SimDriver.h"
#include "../src/moho/UserFrame.h"

namespace sceneaccess {
using namespace Moho;
struct Manager final : CClientManagerImpl {
    Manager():CClientManagerImpl(0,0,false) {}
    void Broadcast(const CMessage&) override { std::abort(); }
};
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Native {
    Manager manager;
    CMarshaller sink{manager};
    CSimDriver driver{sink};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    Rules rules;
    std::unique_ptr<UserFrameReceiver> receiver;
    std::shared_ptr<draw::DebugDraw> refs[4];
    Native() {
        orders.rules=&rules;
        receiver=std::make_unique<UserFrameReceiver>(orders,128,128);
        for (U i=1;i<4;++i) refs[i]=std::make_shared<draw::DebugDraw>();
        RangeOverlaySession session;
        Check(&session.OverlayNames()==&session.names);
    }
    void Terrain(U w,U h,bool enabled,float height) {
        STIMap map(w,h);
        map.SetWater(enabled,height);
        Print(draw::SceneDimensions(map));
        Print(draw::SceneWaterHeight(map));
    }
    void Publish(U a,U b) {
        {
            SimFrame frame;
            frame.mCurrentRequest=refs[a];
            frame.mPendingRequest=refs[b];
            receiver->Apply(frame);
        }
        {
            auto one=receiver->CurrentRequest(),two=receiver->PendingRequest();
            Check(one==refs[a] && two==refs[b]);
            Print(U(one.use_count()));
            Print(U(two.use_count()));
        }
        for (auto& ref:refs) Print(U(ref.use_count()));
    }
};
} // namespace sceneaccess
int main(int argc,char** argv) { return sceneaccess::Run<sceneaccess::Native>(argc,argv); }