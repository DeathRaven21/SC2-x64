#include "lua_stack.h"
#include <cstdio>

using namespace luastack32;
static void Check(bool ok) { if (!ok) std::abort(); }
static void Compare(const char* left, const char* right) {
    U str[7]{0, 0, 0, 0, 0, 0, 15};
    const unsigned length = std::strlen(left);
    Call(0x405770, {0, P(str)}, {P(left), length});
    int cmp = int(Call(0x426870, {0, P(str)}, {P(right)}));
    U ch = Call(0x426aa0, {0, P(str)}, {length / 2});
    std::printf("%d %d %u ", int(Call(0x426900, {}, {P(left), P(right)}) & 255),
                (cmp > 0) - (cmp < 0), unsigned(*reinterpret_cast<unsigned char*>(ch)));
    Call(0x4034a0, {0, P(str)});
}

struct Object {
    U wrapper = 0;
    Slot value{};
    Object *next = nullptr, *prev = nullptr;
};
static void Probe(unsigned kind, bool coroutine, bool negative, int padding) {
    Stack root, other;
    root.global[0x12c / 4] = P(root.state);
    other.state[0] = P(root.global);
    Stack& input = coroutine ? other : root;
    if (coroutine) root.Push({8, P(other.state)});
    for (int j = 0; j < padding; ++j) input.Push(Slot::Number(float(j)));
    U full[4]{}, payload = 0;
    Slot values[]{{}, Slot::Boolean(true), {2, P(full)}, Slot::Number(5.25f), input.String("text"),
                  {5, P(full)}, {7, P(full)}, {9, P(input.closure)}, {10, P(input.closure)}};
    if (kind == 2) {
        payload = padding ? P(full) : 0;
        Slot light{99,~0u};
        Call(0x9b93b0, {}, {payload,P(&light)});
        Check(light.tag==2 && light.value==payload);
        Call(0x9b93d0, {}, {P(input.state),payload});
        Check(input.Top()==padding+1);
        Check(input.Item(padding+1).tag==light.tag && input.Item(padding+1).value==light.value);
    }
    if (kind == 6) payload = P(full + 2);
    if (kind != 2) input.Push(values[kind]);
    U index = negative ? U(-1) : U(padding + 1);
    U ref[]{P(input.wrapper), index};
    U firstArg[]{P(input.wrapper), 1};
    Check(Call(0x4265e0, {}, {P(input.state), index}) == payload);
    Object first, copy, assigned;
    Call(0x4269b0, {0, 0, 0, 0, P(&first), P(ref)});
    // The AI-side copy takes the destination and source in ESI/EDI.
    if (padding%3==0)
        Check(Call(0x632640,{0,0,0,0,P(&copy),P(&first)})==P(&copy));
    else Call(negative ? 0x4268a0 : 0x4239a0, {0, P(&copy)}, {P(&first)});
    Call(0x4269b0, {0, 0, 0, 0, P(&assigned), P(firstArg)});
    Call(0x426620, {0, P(&assigned)}, {P(&copy)});
    Check(root.global[0x134 / 4] == P(&assigned) && assigned.next == &copy && copy.next == &first);
    Check(first.wrapper == P(root.wrapper) && assigned.wrapper == first.wrapper && copy.wrapper == first.wrapper);
    const int fn = int(Call(0x426a10, {}, {P(input.state), index}));
    Check((Call(0x426a50, {P(ref)}) & 255) == U(fn));
    std::printf("%d%d%d%d ", int(Call(0x426540, {}, {P(&first.value)})),
                int(Call(0x426560, {P(&first)}) & 255), fn, int(Call(0x426a10, {}, {P(input.state), U(padding + 2)})));
    Call(0x426690, {}, {P(input.state), U(padding + 1)});
    if (coroutine) Call(0x426690, {}, {P(root.state), 1});
    U restore[]{P(root.state), 0};
    Call(0x4267e0, {0, P(&first)});
    U arg[2]{};
    Call(0x426800, {0, P(&assigned)}, {P(arg)});
    Check(arg[0] == P(root.wrapper) && arg[1] == 2);
    Check(root.Item(1).tag == root.Item(2).tag && root.Item(1).value == root.Item(2).value);
    Check(Call(0x4265e0, {}, {P(root.state), 2}) == payload);
    std::printf("%d %d%d ", root.Top(), int(Call(0x426540, {}, {P(&root.Item(2))})),
                int(Call(0x426a10, {}, {P(root.state), 2})));
    Call(0x422870, {0, P(&copy)});
    Call(0x422870, {0, P(&assigned)});
    Check(!assigned.wrapper && !copy.wrapper && first.prev == nullptr);
    Call(0x426690, {}, {P(root.state), 2});
    Call(0x4267e0, {0, P(&first)});
    std::printf("%d", root.Top());
    Call(0x422870, {0, P(&first)});
    Call(0x426840, {0, P(restore)});
    Check(!root.Top() && !root.global[0x134 / 4]);
}
#include "../luaobject_script.inc"

int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 648);
}
