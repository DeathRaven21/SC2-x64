#include <cstdio>
#include <cstdlib>
#include <vector>
static unsigned seed = 0xb73c90;
static unsigned Pick(unsigned n) {
    seed = 1664525u * seed + 1013904223u;
    return (seed >> 8) % n;
}
static int RunScript(int n) {
    Queue queue;
    std::vector<int> handles;
    for (int i = 0; i < n; ++i) {
        int op = Pick(100);
        float value = float(int(Pick(23)) - 11) * 0.25f;
        if (i % 907 == 906) {
            queue.Clear();
            handles.clear();
        } else if (handles.empty() || op < 42) {
            int id = queue.Push(value, i + 1);
            printf("+%d", id);
            handles.push_back(id);
        } else if (op < 74) {
            queue.ChangeKey(handles[Pick(handles.size())], value);
        } else {
            int id = queue.Top().handle;
            size_t j = 0;
            while (j < handles.size() && handles[j] != id) ++j;
            if (j == handles.size()) return 2;
            handles[j] = handles.back();
            handles.pop_back();
            queue.Pop();
        }
        if (queue.Empty() != handles.empty()) return 3;
        if (!queue.Empty()) {
            const auto e = queue.Top();
            printf(" %d %d %d", int(e.priority * 4), e.node, e.handle);
        }
        putchar('\n');
    }
    while (!queue.Empty()) {
        printf("-%d\n", queue.Top().node);
        queue.Pop();
    }
    return 0;
}
