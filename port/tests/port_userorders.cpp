#include "userorders_fixture.h"
#include "../src/moho/ArmyVariableData.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/UserOrder.h"

namespace userorders {
using namespace Moho;
struct Native {
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage& m) override { Wire(m.Data(),m.Size()); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db;
    SimConsoleContext console;
    UserOrderContext orders{driver,db,console};
    UserUnit units[2];
    UserEntity other;
    std::unique_ptr<UserCommandQueue> missing,mobile,factory;
    std::shared_ptr<bool> flag=std::make_shared<bool>();
    SSTIArmyVariableData army;
    gpg::Rect2i area{0,0,256,256};
    explicit Native(const Sample& s) : db(s.source) {
        for (U i=0;i<2;++i) {
            units[i].mId={12+i};
            orders.entities[12+i]=units+i;
            units[i].mQueue=std::make_unique<UserCommandQueue>(units[i],db);
        }
        other.mId={14};
        orders.entities[14]=&other;
        units[0].mAlternateQueue=std::make_unique<UserCommandQueue>(units[0],db);
        factory=std::make_unique<UserCommandQueue>(units[0],db);
        if (s.initial) {
            gpg::fastvector_n<int,2> ids;
            ids.resize(s.initial,0);
            units[0].mQueue->Apply(ids);
            units[0].mAlternateQueue->Apply(ids);
            factory->Apply(ids);
        }
        if (!s.missing) units[0].mFactoryQueue=std::move(factory);
        if (s.missing) missing=std::move(units[0].mQueue);
        if (!s.mobile) mobile=std::move(units[0].mAlternateQueue);
        for (U i=0;i<3;++i) {
            auto& entity=*orders.entities.at(12+i);
            const auto& view=entity;
            Show(view.ToUserUnit() && view.ToUserUnit()==&entity);
            Show(entity.ToUserUnit() && entity.ToUserUnit()==&entity);
            auto read=[&](const UserCommandQueue* result) {
                Show(!result ? 0 : result==units[0].mQueue.get() ? 1 : result==units[0].mAlternateQueue.get() ? 2 :
                     result==units[0].mFactoryQueue.get() ? 3 : result==units[1].mQueue.get() ? 4 : 5);
            };
            read(view.PrimaryQueue());read(entity.PrimaryQueue());
            read(view.AlternateQueue());read(entity.AlternateQueue());
            read(view.FactoryQueue());read(entity.FactoryQueue());
        }
        orders.playable=&area;
        orders.armies.push_back(&army);
        orders.refresh=flag;
        orders.onIssued=[](const auto& units,const auto&,bool) {
            Show(0xc01);
            for (auto* unit:units) Show(unit->mId.value);
        };
    }
    void Read(UserCommandQueue& queue) {
        Show(queue.Commands().size());
        auto c=queue.Last();
        Show(c?U(c->mConstant.mId):~0u);
    }
    void Submit(const Sample& s,const Order& o,U k) {
        *flag=false;
        driver.mBeat=s.beat+k;
        driver.mPendingSince=1;
        console.army=o.observer?~0u:0;
        army.mUnknown10C=o.ignore;
        army.mUnknown16C=o.limits;
        army.mUnknown170=o.radius;
        army.mPoint164={125,121};
        army.mPoint174={3,6};
        std::memcpy(&units[1].mPosition,o.position,12);
        UserSelection selected;
        for (U i=0;i<o.count;++i) {
            auto* unit=orders.entities.at(12+i);
            selected.try_emplace(unit,unit);
        }
        if (o.expired) selected.try_emplace(nullptr);
        SUnitCommand cmd{EUnitCommandType(o.type)};
        cmd.mTarget={ESTITargetType(o.target),{o.known?o.id:45},units[1].mPosition};
        if (o.factory) orders.IssueFactory(selected,cmd,o.clear);
        else orders.Issue(selected,cmd,o.clear,o.immediate);
        Show(*flag);Show(selected.size());Show(db.mCommands.size());
        Read(missing?*missing:*units[0].mQueue);
        Read(mobile?*mobile:*units[0].mAlternateQueue);
        Read(*units[1].mQueue);
        Read(factory?*factory:*units[0].mFactoryQueue);
        if (auto c=db.Find((s.source<<24)|k)) {
            Show(c->mBeat);Show(c->mPending);Show(c->Count());Show(c->Type());
            for (auto& unit:orders.entities) Show(c->Contains(*unit.second));
            if (k%12==0) {
                orders.IncreaseCount(*c,3);
                Show(c->Count());
                orders.DecreaseCount(*c,2);
                orders.SetType(*c,UNITCOMMAND_FormMove);
                gpg::fastvector_n<SOCellPos,2> cells;
                cells.resize(2,{31,43});
                orders.SetCells(*c,cells,{77,1,-15});
                Show(c->Count());Show(c->Type());Show(c->Cells().size());
                auto target=c->Target(orders.entities);
                U first;
                std::memcpy(&first,&target.position.x,sizeof(first));
                Show(target.type);Show(first);
            }
        }
        if (k%12==9 && !s.missing) {
            *flag=false;
            orders.RemoveLast(selected);
            Show(*flag);Read(*units[0].mQueue);Read(*units[1].mQueue);
        }
    }
};
} // namespace userorders

int main(int argc,char** argv) { return userorders::Run<userorders::Native>(argc,argv); }
