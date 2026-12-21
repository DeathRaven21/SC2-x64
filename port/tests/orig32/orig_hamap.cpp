#include "cache_fixture.h"
#include <cstdio>
#include <cstddef>
struct Rect { int x0, y0, x1, y1; };
static void ReadBlock(int, int, uint16_t*);
static void __thiscall Read(void*, int x, int y, uint16_t* rows) { ReadBlock(x, y, rows); }

struct Map {
    int levels, width, height;
    void* source;
    uint32_t cache[2];
    struct Array { Handle* data; int w,h; } arrays[4];
    struct Bits { uint32_t* mBits; unsigned mWords; int mWidth,mHeight; unsigned stride; } dirty[4];
    bool done;
    unsigned cursor;
    Rect padding;
    Map(unsigned w, unsigned h, unsigned n, Rect pad) {
        static auto fn = Read;
        static auto vt = &fn;
        Cache owner;
        Call(0xb7a780, {0,P(&vt),P(&pad)}, {P(this), w, h, P(&owner), n});
    }
    ~Map() {
        for (int i = 3; i >= 0; --i) Call(0xb5a800, {0,P(&dirty[i])});
        for (int i = 3; i >= 0; --i) Call(0xb7b0d0, {0,P(&arrays[i])});
        Call(0xb76ef0, {P(cache)});
    }
    unsigned Width() const { return width; }
    unsigned Height() const { return height; }
    bool Done() const { return done; }
    unsigned Cursor() const { return cursor; }
    const Bits& Dirty(int k) const { return dirty[k]; }
    const Handle& At(int k, int x, int y) const { return arrays[k].data[y * arrays[k].w + x]; }
    void Invalidate(Rect r) { Call(0xb7af60, {0,0,P(&r),0,P(this)}); }
    void Update(int& budget) { Call(0xb7b030, {0,0,0,0,P(this)}, {P(&budget)}); }
    bool Ensure(unsigned x, unsigned y, unsigned l, int& budget) {
        return (Call(0xb7a9d0, {0,P(this)}, {x,y,l,P(&budget)}) & 255) != 0;
    }
    void Force(unsigned x, unsigned y, unsigned l) { Call(0xb7af30, {0,0,0,0,l,y}, {P(this),x}); }
    Rect Cells(unsigned l, unsigned x, unsigned y) {
        Rect out{};
        Call(0xb7ade0, {P(&out),P(this)}, {x,y,l});
        return out;
    }
    Rect Cells(unsigned l, Rect r) {
        Rect out{};
        Call(0xb7ae10, {P(&out),l}, {P(this),P(&r)});
        return out;
    }
    Rect Indices(unsigned l, unsigned x, unsigned y) {
        Rect out{};
        Call(0xb7ae80, {P(&out),0,l}, {P(this),x,y});
        return out;
    }
    Rect Indices(unsigned l, Rect r) {
        Rect out{};
        Call(0xb7aec0, {P(&out),l}, {P(this),P(&r)});
        return out;
    }
};
static_assert(sizeof(Map) == 0xb0 && offsetof(Map, cursor) == 0x9c);
#include "../hamap_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return RunScript(argc > 1 ? atoi(argv[1]) : 600);
}
