#include "engine_stats.h"
#include "taskcounts.h"
#include "../statstree_fixture.h"
#include <windows.h>
using stats32::U;
using stats32::Engine;
using stats32::Node;
using stats32::Stats;
static Engine& GetStats() { return stats32::Get(); }
static Node* Lookup(const char* path, bool create, unsigned wrapper) {
    auto& stats = GetStats();
    if (!wrapper) return stats32::Lookup(stats, path, create);
    return reinterpret_cast<Node*>(Call(create ? 0x410340 : 0x40b6d0, {0, P(&stats)}, {P(path)}));
}
static void ChangeType(Node* node, int type) { Call(0x4101c0, {0, 0, P(node), 0, U(type)}); }
static int TaskCount(int thread) {
    return taskcounts32::Count(thread ? 0x409ab0 : 0x409980);
}
static void Add(Node* node, int change) { Call(0x4103f0, {P(&change), 0, P(node)}); }

// 0x40b6e0 locks the same nonrecursive mutex as its 0x410220 call.
// Observe that wait without hanging the runner. The lock wrapper ignores
// WAIT_TIMEOUT, so the original then performs its lookup and deletion.
static Stats* removing;
static U waits;
static DWORD WINAPI ObserveWait(HANDLE event, DWORD ms) {
    Check(removing && P(event) == removing->event);
    Check(ms == INFINITE && removing->state == 0x80000001u);
    ++waits;
    return WAIT_TIMEOUT;
}
static void Remove(const char* path) {
    auto& stats = GetStats();
    removing = &stats;
    waits = 0;
    Call(stats.vt[0], {0, P(&stats)}, {P(path)});
    removing = nullptr;
    // Both releases run after the simulated timeout. Discard that lock
    // state and its event before the next independent test.
    Check(waits == 1 && stats.state == 0xc0000000u);
    Call(0x40b860, {0, P(&stats.state)});
    Check(!stats.event);
    stats.state = 0;
}

static void Prepare() {
    taskcounts32::Prepare();
    SetImport(0x10c55ac, reinterpret_cast<void*>(&ObserveWait));
    SetImport(0x10c55b4, reinterpret_cast<void*>(&SetEvent));
    SetImport(0x10c55b8, reinterpret_cast<void*>(&CreateEventA));
    SetImport(0x10c55bc, reinterpret_cast<void*>(&CloseHandle));
    Check(!Call(0x40b810) && (Call(0x40b5d0) & 0xff));
    U lock[2]{1, 2};
    Check(Call(0x40b640, {0, P(lock)}) == P(lock) && !lock[0] && !lock[1]);
    Stats tree{};
    Check(Call(0x40b650, {0, 0, 0, 0, P(&tree)}) == P(&tree));
    stats32::Vector<stats32::Text> tokens{};
    Call(0xb808c0, {0, 0, 0, 0, P("_"), P(&tokens)}, {P("a_b")});
    bool created = false;
    auto find = [&](bool create) {
        return reinterpret_cast<Node*>(Call(0x40ffc0, {}, {P(tree.Root()), P(&tokens), 0, U(create), P(&created)}));
    };
    Check(!find(false) && !created);
    auto* item = find(true);
    Check(item && created && !item->mType);
    created = false;
    Check(find(true) == item && !created);
    Check(Call(0x40feb0, {1, 0, P(&tokens)}) == P(tokens.begin + 1));
    const char* first = nullptr;
    Call(0x40fe90, {P(&first), P(tokens.begin)});
    Check(first == tokens.begin[0].c_str() && *first == 'a');
    auto* oldParent = item->Parent();
    Call(0x40ff00, {P(&item->sibling)});
    Check(!oldParent->FirstChild());
    Call(0x40ff50, {P(&item->sibling), P(tree.Root())});
    Check(oldParent->NextSibling() == item && !item->NextSibling());
    Call(0x40ff20, {P(&item->sibling), P(&oldParent->sibling)});
    Check(item->NextSibling() == oldParent && tree.Root()->FirstChild() == item);
    Call(0x40ff80, {P(&item->sibling), P(tree.Root())});
    Check(item->Parent() == tree.Root() && tree.Root()->FirstChild()->NextSibling() == item);
    Call(0x40f330, {P(tokens.begin), 0, 0, 0, 0, P(tokens.end)}, {0});
    std::free(tokens.begin);
    Call(0x40b880, {0, 0, 0, 0, P(&tree)});
}
static U registered;
static int __cdecl RegisterCleanup(U fn) { registered=fn;return 0; }

static void Finish() {
    auto& stats = GetStats();
    Check(Call(0x40b810) == P(&stats));
    U previous = 0;
    for (U thunk : {0x40b630u, 0x40b980u}) {
        Call(thunk, {P(&previous), P(&stats)});
        Check(Call(0x40b5c0, {P(&previous)}) == P(&stats));
        Check(Call(0x4101b0, {P(&previous)}) == P(&stats));
        previous = 0;
    }
    Call(0x40b5e0, {P(&previous)});
    Check(previous == P(&stats) && (Call(0x40b5d0) & 0xff));
    Call(0x40b920, {previous});
    for (U thunk : {0x40b940u, 0x40b960u, 0x40b600u}) {
        auto* test = static_cast<Engine*>(std::malloc(sizeof(Engine)));
        Check(test && Call(0x40b790, {}, {P(test)}) == P(test));
        auto* item = stats32::Lookup(*test, "A");
        Check(item && item->Parent() == test->Root());
        Call(0x40b840, {0, P(item)});
        Check(!test->Root()->FirstChild());
        item = stats32::Lookup(*test, "B");
        Call(0x40b850, {P(&item)});
        Check(!test->Root()->FirstChild());
        Call(thunk, {thunk == 0x40b960 ? P(&test) : P(test)});
        if (thunk == 0x40b600) {
            Check(Call(0x40b810) == P(test));
            Call(0x40b600, {0});
        }
    }

    // Each participating translation unit registers a separate optional owner.
    HookJump(0xefdfec,reinterpret_cast<void*>(RegisterCleanup));
    struct Owner { U init,cleanup,slot; };
    for (auto& owner : {Owner{0x1089b00,0x10bb900,0x18ed49c},
                        Owner{0x1089fe0,0x10bbd00,0x18ed4d4},
                        Owner{0x108a070,0x10bbd80,0x18ed4e0},
                        Owner{0x108a110,0x10bbda0,0x18ed4f8},
                        Owner{0x108c4e0,0x10bd680,0x18eff7c},
                        Owner{0x108c630,0x10bd7a0,0x18eff8c},
                        Owner{0x108c840,0x10bd940,0x18eff90},
                        Owner{0x108ca10,0x10bdab0,0x18eff94},
                        Owner{0x108cc10,0x10bdb90,0x18f030c},
                        Owner{0x108d0b0,0x10bdf00,0x18f0684},
                        Owner{0x108d490,0x10be180,0x18f07c0},
                        Owner{0x108d4f0,0x10be1a0,0x18f07d8},
                        Owner{0x108d8e0,0x10be480,0x18f07ec},
                        Owner{0x108dd30,0x10be640,0x18f0c1c},
                        Owner{0x108dd40,0x10be660,0x18f0eb8},
                        Owner{0x108dd90,0x10be6b0,0x18f0ebc},
                        Owner{0x108dda0,0x10be6d0,0x18f0ec0},
                        Owner{0x108ddb0,0x10be6f0,0x18f0ec4},
                        Owner{0x108ddc0,0x10be710,0x18f0ec8},
                        Owner{0x108ddd0,0x10be730,0x18f0ecc},
                        Owner{0x108e180,0x10be750,0x18f1630},
                        Owner{0x108e510,0x10be860,0x18f1c40}}) {
        U& slot=*reinterpret_cast<U*>(owner.slot);
        Call(owner.init);
        Check(registered==owner.cleanup && !slot);
        Call(registered);
        auto* tree=static_cast<Engine*>(std::malloc(sizeof(Engine)));
        Check(tree && Call(0x40b790,{},{P(tree)})==P(tree));
        slot=P(tree);
        auto* child=stats32::Lookup(*tree,"Renderer");
        Check(child && child->Parent()==tree->Root());
        Call(registered);
        slot=0;
    }
}

#include "../statstree_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 1000);
}
