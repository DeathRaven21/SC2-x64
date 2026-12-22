#include "armyrelation_fixture.h"
#include "ClientManager.h"
#include "ResearchPanel.h"
#include "ScriptState.h"
#include "UserArmyLua.h"
#include "UserOrder.h"
#include "UserResearch.h"
extern "C" {
#include "lua.h"
}

namespace armyrelation {
using namespace Moho;
struct Native {
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { std::abort(); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB commands{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,commands,view};
    UserArmyContext player{0};
    UserArmy army[4];
    ScriptState script;
    ResearchPanel panel{script.Get(),orders};
    Native() {
        for (U a=0;a<4;++a) {
            army[a].mConstant.mArmyName=names[a];
            player.armies.push_back(army+a);
        }
    }
    void Lookup(const std::string& source) {
        Check(!script.Run(source.c_str(),"@lookup"));
        lua_getglobal(script.Get(),"sample");
        auto* p=ResolveUserArmy(&player,script.Get(),-1);
        lua_pop(script.Get(),1);
        std::printf("%u\n",p ? U(p-army)+1 : 0);
    }
    void Test(const Trial& q) {
        orders.player=q.Active() ? &player : nullptr;
        for (U a=0;a<4;++a) {
            army[a].mConstant.mIndex=q.Id(a);
            for (U k=0;k<3;++k) {
                auto& set=army[a].mVariable.mSets[k];
                set=BVIntSet{};
                for (U i=0;i<4;++i) if (q.Mask(a,k)&(1u<<i)) set.Add(i);
            }
        }
        Check(!script.Run(probe,"@armyrelation"));
        lua_getglobal(script.Get(),"result");
        std::puts(lua_tostring(script.Get(),-1));
        lua_pop(script.Get(),1);
    }
};
} // namespace armyrelation
int main(int argc,char** argv) { return armyrelation::Run<armyrelation::Native>(argc,argv); }
