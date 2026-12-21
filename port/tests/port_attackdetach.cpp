#include "attackdetach_fixture.h"
#include "../src/moho/AiAttackerImpl.h"

namespace attackdetach {
using namespace Moho;
struct Native {
    struct Observer final : Listener<EAiAttackerEvent> {
        void OnEvent(EAiAttackerEvent) override { std::abort(); }
    } entries[6];
    std::unique_ptr<IAiAttacker> owner;
    explicit Native(U) : owner(std::make_unique<CAiAttackerImpl>()) {}
    void Attach(U j) { owner->Subscribe(entries[j]); }
    void Destroy(U) { owner.reset(); }
    bool Linked(U j) { return entries[j].Subscribed(); }
    void Remove(U j) { entries[j].Unsubscribe(); }
};
} // namespace attackdetach

int main(int argc,char** argv) {
    return attackdetach::Run<attackdetach::Native>(argc>1 ? std::atoi(argv[1]) : 384);
}
