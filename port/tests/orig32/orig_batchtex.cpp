#include "batchtex.h"
#include "../batchtex_fixture.h"

using namespace batchtest;
using namespace batch32;

static void RoundTrip(U w, U h, U pitch, U dest, U pad, const Bytes& blocks) {
    const U rows = (h + 3) / 4;
    auto* data = reinterpret_cast<Data*>(Call(0xefe00e, {}, {sizeof(Data)}));
    *data = {};
    Shared<Data> ref{data, nullptr};
    Call(0x454390, {0, P(&ref.control)}, {P(data)});
    auto assign = [&](U a, U b) { return Call(0x44d790, {a}, {P(data), b, P(blocks.data()), pitch}) & 255; };
    Check(assign(w, h) && !assign(0, h) && !assign(w, 0));
    auto create = [&](U a, U b) {
        Shared<Raw> tex{};
        Call(0x44dc10, {0, a}, {P(&tex), b, P(data->first)});
        return tex;
    };
    Check(!create(0, h).ptr && !create(w, 0).ptr);
    Shared<Raw> raw = create(w, h);
    Check(raw.ptr && raw.ptr->data.ptr->last - raw.ptr->data.ptr->first == data->last - data->first);
    Check(!std::memcmp(raw.ptr->data.ptr->first, data->first, data->last - data->first));
    Raw tex{};
    Call(0x44dac0, {P(&tex), 0, 0, 0, 0, P(&ref)}, {pad});
    Node head{&tex.link, &tex.link};
    tex.link = {&head, &head};
    std::printf("%u %u %u %u ", tex.width, tex.height, tex.border, ref.control->strong);
    Bytes copied(dest * rows, 0xdb);
    Call(0x44db20, {0, P(&tex)}, {P(copied.data()), dest});
    Dump(copied.data(), copied.size());
    Bytes alpha;
    for (U y = 0; y < tex.height; ++y)
        for (U x = 0; x < tex.width; ++x) {
            const auto a = Byte(Call(0x44db30, {0, P(&tex)}, {x, y}));
            Check(a == Byte(Call(0x44db30, {0, P(raw.ptr)}, {x + pad, y + pad})));
            alpha.push_back(a);
        }
    Dump(alpha.data(), alpha.size());
    Call(0x44db90, {}, {P(&tex)});
    Check(ref.control->strong == 1 && head.next == &head && head.prev == &head);
    Call(0x44da50, {P(&ref)});
    Call(0x42fcb0, {P(&raw)});
}

static const Bytes* source;
extern "C" __attribute__((used)) U __cdecl ReadBatch(U view, const char* name) {
    std::printf("read(%s) ", name);
    Call(0xb5abb0, {0, U(source->size())}, {view, P(source->data())});
    return view;
}
static __attribute__((naked)) void ReadFileView() {
    // 0x475430 has its result buffer in ESI, path on the stack.
    asm volatile("pushl 4(%esp)\n\tpushl %esi\n\tcall _ReadBatch\n\taddl $8,%esp\n\tret");
}
static void Load(const char* path, bool device, const Bytes& file) {
    source = &file;
    static U gal = 0x13a71d4; // actual D3D9 ReadDxt5DDS vtable slot
    *reinterpret_cast<U*>(0x18f3238) = device ? P(&gal) : 0;
    Shared<Data> out{};
    Call(0x44d8f0, {}, {P(&out), P(path)});
    std::printf("data=%d ", int(out.ptr != nullptr));
    if (out.ptr) {
        std::printf("%u %u ", out.ptr->width, out.ptr->height);
        Dump(out.ptr->first, out.ptr->last - out.ptr->first);
    }
    Call(0x42fd70, {P(&out)});
}

#include "../batchtex_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    HookJump(0x475430, reinterpret_cast<void*>(ReadFileView));
    return Run(argc > 1 ? std::atoi(argv[1]) : 224);
}
