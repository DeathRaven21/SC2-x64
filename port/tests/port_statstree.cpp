#include "../src/moho/EngineStats.h"
#include "../src/moho/Task.h"
#include "statstree_fixture.h"
#include <thread>
#include <memory>
using Node = Moho::StatItem;
using Moho::EngineStats;

static EngineStats& GetStats() { return EngineStats::Get(); }
static Node* Lookup(const char* path, bool create, unsigned) {
    return GetStats().GetItem(path, create);
}
static void ChangeType(Node* node, int type) { node->SetType(type); }
static int TaskCount(int thread) {
    return thread ? Moho::TaskThreadInstanceCount() : Moho::TaskInstanceCount();
}
static void Add(Node* node, int change) { node->Add(change); }
static void Remove(const char* path) { GetStats().Remove(path); }
static void Prepare() {
    Moho::Stats<Node> tree;
    bool created = false;
    Check(!tree.FindUnlocked("a_b", false, &created) && !created);
    auto* item = tree.FindUnlocked("a_b", true, &created);
    Check(item && created && !item->mType);
    created = false;
    Check(tree.FindUnlocked("a_b", true, &created) == item && !created);
    item->SetParent(tree.Root());
    Check(item->Parent() == tree.Root() && tree.Root()->FirstChild()->NextSibling() == item);
}
static void Finish() {
    // Exercise native locking under contention. No worker removes a node
    // whose pointer might be held by another worker.
    Moho::Stats<Node> tree;
    auto worker = [&tree] {
        for (unsigned i = 0; i < 1500; ++i) tree.GetItem("Concurrency_Fixed")->Add(1);
    };
    std::thread a(worker), b(worker), c(worker);
    worker();
    a.join(); b.join(); c.join();
    auto* node = tree.GetItem("Concurrency_Fixed", false);
    Check(node && node->mValue == 6000 && !node->NextSibling());
    Check(!tree.GetItem("____"));

    // Removal and a lookup may interleave. Do not retain a raw leaf after
    // dropping the tree lock. Both counters start and finish at zero here.
    auto& stats = GetStats();
    stats.Remove("Instance Counts");
    Check(!TaskCount(0) && !TaskCount(1));
    auto readCounters = [] {
        for (int i = 0; i < 1500; ++i) Check(!TaskCount(i & 1));
    };
    std::thread reader(readCounters);
    for (int i = 0; i < 1500; ++i) stats.Remove("Instance Counts");
    reader.join();
    Check(!TaskCount(0) && !TaskCount(1));

    for (unsigned i=0;i<20;++i) {
        std::unique_ptr<EngineStats> owner;
        owner.reset();
        owner=std::make_unique<EngineStats>();
        auto* child=owner->GetItem("Renderer",true);
        Check(child && child->Parent()==owner->Root());
    }
}
#include "statstree_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? std::atoi(argv[1]) : 1000); }
