#include "engine_stats.h"
#include "../statstorage_fixture.h"
#include <windows.h>

struct Node {
    struct Link { Link *prev, *next; Node *parent, *item; };
    U index;
    Link sibling, children;
    explicit Node(U i) : index(i) {
        Call(0x40f740, {P(&sibling)});
        Check(!Parent() && !FirstChild() && NextSibling() == this && children.parent == this);
    }
    ~Node() {
        Call(0x40f7b0, {P(&sibling)});
        Check(!Parent() && !FirstChild() && NextSibling() == this);
    }
    Node* Parent() const { return sibling.parent; }
    Node* FirstChild() const { return children.next->item; }
    Node* NextSibling() const { return sibling.next->item; }
    void SetParent(Node* other) { Call(0x40ff80, {P(&sibling), P(other)}); }
};
static_assert(offsetof(Node, sibling) == 4 && offsetof(Node, children) == 20);

static void CheckRecursive() {
    SetImport(0x10c5588, reinterpret_cast<void*>(GetCurrentThreadId));
    SetImport(0x10c55bc, reinterpret_cast<void*>(CloseHandle));
    U mutex[4]{1, 2, 3, 4};
    Call(0x40fd40, {P(mutex)});
    Check(!(mutex[0] | mutex[1] | mutex[2] | mutex[3]));
    U first[]{P(mutex), 0}, second[]{P(mutex), 0};
    Call(0x41b1f0, {}, {P(first)});
    Call(0x41b1f0, {}, {P(second)});
    Check(mutex[0] == 2 && mutex[1] == GetCurrentThreadId());
    Call(0x41b2d0, {P(second)});
    Check(mutex[0] == 1);
    Call(0x41b2d0, {P(first)});
    Check(!mutex[0] && !mutex[1]);
    Call(0x40eff0, {0, P(mutex + 2)});
    Check(mutex[3]);
    Call(0x40fd90, {0, P(mutex)});
    Check(!mutex[3]);
}

static void Compare(const std::string& a, const std::string& b, U start, U count) {
    stats32::Vector<stats32::Text> v{};
    Call(0x40f270, {P(&v)});
    Check(Call(0x40f230, {0, 0, 0, 0, 2, P(&v)}) & 255);
    Check(v.begin == v.end && v.cap == v.begin + 2);
    for (auto* s : {&a, &b}) {
        auto& entry = *v.end++;
        entry = {};
        entry.capacity = 15;
        Call(0x405770, {0, P(&entry)}, {P(s->data()), U(s->size())});
    }
    Check(Call(0x40f6f0, {P(&v)}) == 2);
    auto first = v.begin, second = first + 1;
    U length = first->size < second->size ? first->size : second->size;
    floats::Print(Call(0x40f580, {}, {P(first->c_str()), P(second->c_str()), length}));
    floats::Print(Call(0x40f600, {0, P(first)}, {start, count, P(second->c_str()), second->size}));
    floats::Print(Call(0x84a160, {0,P(first),0,0,P(second->c_str())}));
    floats::Print(Call(0x40f670, {P(second), P(first)}));
    floats::Print(Call(0x40f6a0, {P(second), P(first)}));
    Call(start & 1 ? 0x40f3d0 : 0x40f410, {0, 0, 0, 0, P(&v)});
    Check(!v.begin && !v.end && !v.cap);
}
#include "../statstorage_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    SetImport(0x10c55b8, reinterpret_cast<void*>(CreateEventA));
    return Run(argc > 1 ? std::atoi(argv[1]) : 4096);
}
