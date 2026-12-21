#include "orig32.h"
#include <cstdlib>
#include <cstring>

struct Queue {
    struct Entry { float priority; int node; int handle; };
    uint32_t proxy;
    Entry *first, *end, *cap;
    uint32_t proxy2;
    int *index, *indexEnd, *indexCap, freeHead;

    Queue() { Call(0xb71f20, {}, {P(this)}); }
    ~Queue() { free(first); free(index); }
    bool Empty() const { return first == end; }
    Entry Top() const { return *first; }
    void Clear() { Call(0xb71f70, {0, 0, 0, 0, P(this)}); }
    int Push(float f, int node) {
        uint32_t bits;
        memcpy(&bits, &f, 4);
        return Call(0xb73c90, {0, 0, 0, 0, P(this)}, {bits, unsigned(node)});
    }
    void ChangeKey(int handle, float priority) {
        Regs r{P(this), unsigned(handle)};
        memcpy(&r.xmm0, &priority, 4);
        Call(0xb73d20, r);
    }
    void Pop() { Call(0xb74190, {P(this)}); }
};
#include "../haqueue_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return RunScript(argc > 1 ? atoi(argv[1]) : 50000);
}
