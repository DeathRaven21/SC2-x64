#include "userresearch_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/SimDriver.h"
#include "../src/moho/UserResearch.h"

namespace userresearch {
using namespace Moho;
struct Native {
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage& m) override { Wire(m.Data(),m.Size()); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserArmyContext player;
    UserArmy armies[2];
    UserResearchCommandDB& db=player.research;
    UserResearchQueue& queue=armies[0].mResearchQueue;
    explicit Native(U source):player(source) { player.armies={armies,armies+1}; }
    void Apply(U* ids,U n) {
        std::vector<ResearchCmdId> entries;
        for (U k=0;k<n;++k) entries.push_back({ids[k]});
        queue.Apply(db,entries);
    }
    void Create(U id,U value,bool pending,U beat) {
        SResearchCommand s(value,2*value+3);
        s.mId={id};
        db.Create(SSTIResearchCommandConstantData(s),pending,beat);
    }
    void Confirm(U id,U index,U type,U value) {
        auto& command=*db.Find({id});
        SSTIResearchCommandVariableData data;
        data.mUnknown00=int(index);
        data.mType=EResearchCommandType(type);
        data.mWord8=value;
        command.Apply(data);
        command.Confirm();
    }
    void Erase(U* ids,U n) {
        std::vector<ResearchCmdId> entries;
        for (U k=0;k<n;++k) entries.push_back({ids[k]});
        db.Remove(entries);
    }
    U Allocate() { return db.Allocate().value; }
    void Add(U id,U beat,U which) { armies[which].mResearchQueue.Add(*db.Find({id}),beat); }
    void Clear(U beat) { queue.Clear(beat); }
    void Remove(U id,U beat) { queue.Remove(*db.Find({id}),beat); }
    void Advance(U beat) {
        for (auto& army:armies) army.mResearchQueue.Advance(beat);
        db.Advance(beat);
    }
    void Submit(U army,U beat,U tech,U position,bool clear) {
        driver.mBeat=beat;
        driver.mPendingSince=1;
        player.IssueResearch(driver,army,SResearchCommand(tech,position),clear);
    }
    U Id(UserResearchCommand* c) { return c?c->mConstant.mId.value:~0u; }
    U Last(U army) { return Id(armies[army].mResearchQueue.Last()); }
    void Read(U id,U which=0) {
        auto& q=armies[which].mResearchQueue;
        Show(U(q.Commands().size()));
        for (auto& entry:q.Commands()) Show(Id(entry.Get()));
        Show(Id(q.First()));Show(Last(which));
        auto* c=db.Find({id});
        Show(c!=nullptr);
        if (!c) return;
        Show(q.Contains(c));
        Show(c->mConstant.mWord4);Show(c->mConstant.mWord8);
        Show(c->mVariable.mUnknown00);Show(c->Type());Show(c->Word8());
        Show(c->mPending);Show(c->mBeat);Show(U(c->mEdits.size()));
        if (!c->mEdits.empty()) {
            auto& e=c->mEdits.back();
            Show(e.beat);Show(e.kind);Show(U(e.armies.size()));
        }
    }
};
} // namespace userresearch

int main(int argc,char** argv) {
    return userresearch::Run<userresearch::Native>(argc,argv);
}
