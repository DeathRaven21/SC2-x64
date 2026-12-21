#include "cmdunits_fixture.h"
#include "../src/moho/CommandList.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/Unit.h"

namespace cmdunits {
using namespace Moho;
struct Agent final : NavigationAgent {
    std::shared_ptr<U> owner;
    void JoinGroup(const std::weak_ptr<NavigationGroup>& group) override {
        auto ptr=group.lock();
        Check(ptr && ptr.use_count()==2);
        std::putchar('g');
        Show(*reinterpret_cast<U*>(ptr.get()));
    }
};

struct Native {
    Unit actors[nUnits];
    Agent agents[nUnits];
    CUnitCommand commands[nCommands];
    CUnitCommandIL queues[nUnits];

    static void Prepare() {
        std::weak_ptr<NavigationGroup> group;
        Check(group.expired());
        Unit unit;
        CUnitCommand command;
        CUnitCommandList list;
        bool rejected=false;
        try { AttachCommand(command,&unit,list,-2); }
        catch (const std::out_of_range&) { rejected=true; }
        Check(rejected && list.empty() && command.mUnits.mMembers.empty());
        AttachCommand(command,&unit);
        DetachCommand(command,&unit,list);
        Check(list.empty() && command.mUnits.mMembers.empty());
    }
    void Configure(U i,U id,U tag,U mode) {
        auto& agent=agents[i];
        actors[i].mConstant.mEntity.value=id;
        actors[i].mNavigationAgent=mode?&agent:nullptr;
        agent.mTag=tag;
        if (mode>1) {
            agent.owner=std::make_shared<U>(i+1);
            agent.mGroup=std::shared_ptr<NavigationGroup>(
                agent.owner,reinterpret_cast<NavigationGroup*>(agent.owner.get()));
            if (mode==2) agent.owner.reset();
        }
    }
    void Related(U i,U j) {
        Unit* other=j==nUnits?nullptr:actors+j;
        actors[i].mRelatedUnit.Set(other);
        Check(actors[i].mRelatedUnit.Get()==other);
    }
    void Change(U c,U i,bool add,bool front,U dead,U n,bool group) {
        auto& cmd=commands[c];
        Unit* unit=i==nUnits?nullptr:actors+i;
        cmd.mUnknown120=group;
        cmd.mDirty=false;
        if (unit) {
            unit->mVariable.mUnknown115=dead&1;
            unit->mUnknown1A1=dead&2;
        }
        if (c==direct) {
            if (add) AttachCommand(cmd,unit);
            else DetachCommand(cmd,unit);
        } else {
            auto& v=queues[unit?i:0].mCommands;
            int index=int(n%(v.size()+1));
            if (!front) index=-index-1;
            if (add) AttachCommand(cmd,unit,v,index);
            else DetachCommand(cmd,unit,v);
        }
        std::putchar('0'+int(cmd.mDirty));
    }
    void Dump() {
        for (auto& cmd:commands) {
            std::putchar('/');
            Show(cmd.mUnits.mMembers.capacity());
            for (auto* member:cmd.mUnits.mMembers) Show(member->mConstant.mEntity.value);
            std::putchar(':');
            for (auto* link=cmd.mWeakHead;link;link=link->mNext) {
                bool found=false;
                for (U i=0;i<nUnits;++i) {
                    auto& v=queues[i].mCommands;
                    for (U j=0;j<v.size();++j)
                        if (link==&v[j]) {
                            Show(i*16+j);
                            found=true;
                        }
                }
                Check(found);
            }
        }
        for (auto& q:queues) {
            std::putchar('|');
            Show(q.mCommands.capacity());
            for (auto& v:q.mCommands) Show(U(v.Get()-commands));
        }
    }
};
} // namespace cmdunits

int main(int argc,char** argv) {
    return cmdunits::Run<cmdunits::Native>(argc>1?std::atoi(argv[1]):256);
}
