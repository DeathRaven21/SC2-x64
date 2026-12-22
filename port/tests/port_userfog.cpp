#include "userfog_fixture.h"
#include "UserFog.h"
#include "UserResearch.h"
#include "ThreadDispatch.h"
#include "Console.h"
#include "IntelGrid.h"
#include "SimVectorCount.h"
#include <memory>

namespace userfog {
using namespace Moho;
struct Native {
    STIMap map;
    UserArmyContext player{0};
    std::unique_ptr<UserArmy> owners[16];
    UserArmy focus;
    UserFog::Sources sources;

    static void Start() {
        MainThreadDispatcher().RegisterCurrentThread();
        UserArmyContext empty{0};
        Image small(7,0x33),copy=small;
        UserFog::Mask(empty,~0u,{0,0,4,2},4,2,small);
        UserFog::Mask(empty,~0u,{0,0,4,2},-1,2,small);
        Check(small==copy);
        auto* command=Console::Get().Find("ren_FogIntensity");
        Check(command);
        std::printf("%s [%s] %d\n",command->Name(),command->Help(),UserFog::intensity);
    }
    static void Stop() {
        Check(SimVectorCount<4>(0x3fffffffu)==0x3fffffffu);
        try { SimVectorAppendCapacity<4>(0x3fffffffu); }
        catch (const std::length_error& error) {
            Check(std::string(error.what())=="vector<T> too long");
            return;
        }
        std::abort();
    }
    static int Set(const char* line) {
        Console::Get().Execute(line);
        return UserFog::intensity;
    }
    explicit Native(const Trial& q):map(int(2*q.width),int(2*q.height)),focus(player,{}) {
        focus.mConstant.mIndex=q.focus;
        focus.mConstant.mGrids[0]=std::make_shared<CIntelGrid>(map,2);
        for (U j=0;j<q.n;++j) {
            auto& army=owners[j]=std::make_unique<UserArmy>();
            player.armies.push_back(army.get());
            if (q.Allies(j)) army->mVariable.mSets[ALLIANCE_Ally].Add(q.focus);
            auto& grid=army->mConstant.mGrids[0];
            grid=std::make_shared<CIntelGrid>(map,2);
            for (U i=0;i<q.width*q.height;++i) grid->Cell(i%q.width,i/q.width)=q.Cell(j,i);
        }
    }
    void Write(const Trial& q,Image& image) {
        auto* r=q.rect;
        UserFog::Write(focus,{r[0],r[1],r[2],r[3]},q.pitch,image);
    }
    void Mask(const Trial& q,const int* r,Image& image) {
        UserFog::Mask(player,q.focus,{r[0],r[1],r[2],r[3]},int(q.pitch),int(q.height/2),image);
    }
    U Gather(const Trial& q) { return UserFog::Gather(player,q.focus,sources); }
    U Size() const { return U(sources.size()); }
    U Capacity() const { return U(sources.capacity()); }
    void Insert(U pos,U id) {
        UserFog::Insert(sources,pos,owners[id]->mConstant.mGrids[0]->Cells().data());
    }
    U At(U index) {
        for (U j=0;j<player.armies.size();++j)
            if (sources.at(index)==owners[j]->mConstant.mGrids[0]->Cells().data()) return j;
        std::abort();
    }
};
} // namespace userfog
int main(int argc,char** argv) { return userfog::Run<userfog::Native>(argc,argv); }
