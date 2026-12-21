#include "orig32.h"
#include "../../include/gpg/TriangleClip.h"
#include "../float_fixture.h"
using namespace gpg;
struct VertexList {
    Vector3* first;
    Vector3* last;
    VertexList() { Call(0xb8e040,{P(this)}); }
    ~VertexList() { Call(0xb8e090,{P(this)}); }
    void Clear() { Call(0xb8e0b0,{P(this)}); }
    size_t Size() const { return Call(0xb8e100,{P(this)}); }
    size_t Capacity() const { return Call(0xb8e2b0,{P(this)})/sizeof(Vector3); }
    const Vector3& operator[](size_t i) const {
        return *reinterpret_cast<Vector3*>(Call(0xb8e160,{uint32_t(i),P(this)}));
    }
    void Append(Vector3 v) { Call(0xb8e170,{0,0,0,0,P(&v),P(this)}); }
    void ResizeSix() { Call(0xb8e0c0,{0,0,0,0,0,P(this)}); }
};
static void ClipTriangle(const Triangle& t, const Plane& p, VertexList& front, VertexList& back) {
    Call(0xb8dc50,{P(&front),P(&t.c)},
         {P(&t.a),P(&t.b),P(&p.normal),floats::Bits(p.distance),P(&back)});
}
static bool Intersects(const Cone& c, float range, const Triangle& t, Vector3 normal) {
    return Call(0xb8a770,{0,P(&t.b),P(&t.a)},
                {P(&c.apex),P(&c.axis),floats::Bits(c.cosine),floats::Bits(range),P(&t.c),P(&normal)}) & 255;
}
static int __cdecl SkipAtExit(void*) { return 0; }
static void* __cdecl Reallocate(void* p, size_t n) { return std::realloc(p,n); }
#include "../clip_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xbbb800,reinterpret_cast<void*>(Reallocate));
    HookJump(0xefdfec,reinterpret_cast<void*>(SkipAtExit));
    int result = Run(argc > 1 ? atoi(argv[1]) : 15000);
    Call(0xb8e090,{0x18f964c});
    return result;
}
