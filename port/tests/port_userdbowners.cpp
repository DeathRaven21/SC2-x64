#include "userdbowners_fixture.h"
#include "../src/moho/UserResearch.h"
#include <memory>

namespace userdbowners {
using namespace Moho;
struct Native {
    std::unique_ptr<UserCommandDB> orders;
    std::unique_ptr<UserResearchCommandDB> research;
    ScopedWeakPtr<UserCommand> commands[24];
    ScopedWeakPtr<UserResearchCommand> techs[24];
    Native(bool isResearch,U source,bool create) {
        if (create) {
            if (isResearch) research=std::make_unique<UserResearchCommandDB>(source);
            else orders=std::make_unique<UserCommandDB>(source);
        }
    }
    void Watch(U index,U key,bool predicted,U beat) {
        if (research) {
            SResearchCommand c(beat,beat*2u+3);
            c.mId={key};
            auto& cmd=research->Create(SSTIResearchCommandConstantData(c),predicted,beat);
            Check(&cmd==research->Find({key}));
            techs[index].Set(&cmd);
        } else {
            SSTICommandConstantData c;
            c.mId=int(key);
            c.mFormationId=int(beat);
            c.mData="user command database";
            auto& cmd=orders->Create(c,predicted,beat);
            Check(&cmd==orders->Find(key));
            commands[index].Set(&cmd);
        }
    }
    void Describe() {
        std::printf(" %u",research?U(research->mCommands.size()):orders?U(orders->mCommands.size()):~0u);
        for (auto& link:commands) if (link.Get()) std::printf(" %x",U(link.Get()->mConstant.mId));
        for (auto& link:techs) if (link.Get()) std::printf(" %x",link.Get()->mConstant.mId.value);
    }
    void Release() { orders.reset();research.reset(); }
    void Validate() {
        for (auto& link:commands) Check(!link.mOwner && !link.mNext);
        for (auto& link:techs) Check(!link.mOwner && !link.mNext);
    }
};
} // namespace userdbowners
int main(int argc,char** argv) { return userdbowners::Run<userdbowners::Native>(argc,argv); }
