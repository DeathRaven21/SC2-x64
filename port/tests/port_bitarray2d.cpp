// port64_bitarray2d.exe: runs tests/bitarray2d_script.inc against the 64-bit port of the gpg 2D bit array.
#include "gpg/BitArray2D.h"
#include <cstdlib>
#include <cstdio>
#include <new>
static gpg::BitArray2D* g_a = nullptr;
static void A_destroy() { delete g_a; g_a=nullptr; }
static void A_new(int w=-1,int h=0) {
    A_destroy();
    g_a=w<0 ? new gpg::BitArray2D : new gpg::BitArray2D(w,h);
    std::printf("new %d %d %u %u %d\n",g_a->mWidth,g_a->mHeight,g_a->mStride,g_a->mWords,g_a->mBits!=nullptr);
}
static void A_resize(int w, int h) { g_a->Resize(w, h); }
static void A_copy() { gpg::BitArray2D* c = new gpg::BitArray2D(*g_a); delete g_a; g_a = c; }
static void A_setBit(int x, int y, bool set) { if (set) g_a->Set(static_cast<unsigned>(x), y); else g_a->Clear(static_cast<unsigned>(x), y); }
static void A_fill(int x, int y, int w, int h, bool v) { g_a->FillRect(x, y, w, h, v); }
static bool A_any(int x, int y, int w, int h) { return g_a->AnyInRect(x, y, w, h); }
static bool A_find(int* x, int* y, unsigned* cursor) { return g_a->FindSetBit(x, y, cursor); }
static unsigned A_words() { return g_a->mWords; }
static unsigned A_hash() { unsigned v = 2166136261u; for (unsigned i = 0; i < g_a->mWords; i++) v = (v ^ g_a->mBits[i]) * 16777619u; return v; }
#include "bitarray2d_script.inc"
int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 20000); }
