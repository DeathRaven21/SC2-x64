#include "gpg/TriangleClip.h"
#include "CollisionMath.h"
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>

namespace gpg::collision {

static_assert(sizeof(Vector3*) % alignof(Vector3) == 0);
static_assert(sizeof(VertexList) == 2*sizeof(Vector3*));
static constexpr size_t Prefix = sizeof(Vector3*);
static constexpr size_t MaxVertices = (std::numeric_limits<size_t>::max()-Prefix)/sizeof(Vector3);

void* VertexList::Block() const { // 0xb8e2e0
    return first ? reinterpret_cast<unsigned char*>(first)-Prefix : nullptr;
}

VertexList::VertexList(size_t size) { // 0xb8e050
    Reallocate(size);
    last = first+size;
}

VertexList::~VertexList() { // 0xb8e090, 0xb8e210
    std::free(Block());
}

size_t VertexList::Capacity() const { // 0xb8e2b0, 0xb8e350
    if (!first) return 0;
    Vector3* limit;
    std::memcpy(&limit,Block(),Prefix);
    return size_t(limit-first);
}

void VertexList::Reallocate(size_t capacity) { // 0xb8e2f0
    size_t count = Size();
    if (capacity > MaxVertices) throw std::bad_array_new_length();
    auto block = static_cast<unsigned char*>(std::realloc(Block(),Prefix+capacity*sizeof(Vector3)));
    if (!block) throw std::bad_alloc();
    first = reinterpret_cast<Vector3*>(block+Prefix);
    last = first+count;
    Vector3* limit = first+capacity;
    std::memcpy(block,&limit,Prefix);
}

void VertexList::Grow(size_t count) { // 0xb8e240
    if (!count) return;
    size_t size = Size();
    if (count > MaxVertices-size) throw std::bad_array_new_length();
    if (size+count > Capacity()) Reallocate(size+(count < size/2 ? size/2 : count));
    last += count;
}

void VertexList::ResizeSix() { // 0xb8e0c0
    if (Size() < 6) Grow(6-Size());
    else last = first+6;
}

namespace {
// 0xb8dd90. Points within 0.001 of the plane go to both sides. When
// there are no strictly negative points, only the back list is cleared.
void Split(const VertexList& points, const Plane& plane, VertexList& front, VertexList& back) {
    auto onPlane = [](float d) { return d >= -.001f && d <= .001f; };
    bool hasFront = false, hasBack = false;
    Vector3 prev = points[points.Size()-1];
    float previous = Zyx(prev,plane.normal)-plane.distance;
    for (size_t i = 0; i < points.Size(); ++i) {
        Vector3 p = points[i];
        float d = Yzx(plane.normal,p)-plane.distance;
        if (onPlane(d)) {
            front.Append(p);
            back.Append(p);
        } else {
            if (!onPlane(previous) && d*previous < 0) {
                Vector3 edge = prev-p;
                float t = (-1.f/plane.normal.Dot(edge))*d;
                Vector3 crossing = p+edge*t;
                front.Append(crossing);
                back.Append(crossing);
            }
            if (d >= .001f) {
                front.Append(p);
                hasFront = true;
            } else {
                back.Append(p);
                hasBack = true;
            }
        }
        prev = p;
        previous = d;
    }
    if (!hasBack) back.Clear();
    else if (!hasFront) front.Clear();
}

void Triangulate(VertexList& list) {
    if (list.Size() == 4) {
        list.ResizeSix();
        list[4] = list[0];
        list[5] = list[2];
    }
}
}

void ClipTriangle(const Triangle& t, const Plane& plane, VertexList& front, VertexList& back) { // 0xb8dc50
    // SC2's three-vertex scratch list at 0x18f964c is private to this routine.
    // Keep a separate instance per thread to avoid simultaneous writes.
    static thread_local VertexList points(3);
    points[0] = t.a;
    points[1] = t.b;
    points[2] = t.c;
    Split(points,plane,front,back);
    Triangulate(front);
    Triangulate(back);
}

bool Intersects(const Cone& cone, float range, const Triangle& t, Vector3 normal) { // 0xb8a770
    Vector3 point = cone.apex+cone.axis*(cone.cosine*range);
    VertexList front, back;
    ClipTriangle(t,{cone.axis,Zyx(cone.axis,point)},front,back);
    for (size_t i = 0; i+2 < front.Size(); i += 3) {
        Triangle piece{front[i],front[i+1],front[i+2]};
        if (Intersects(Sphere{cone.apex,range},piece)) return true;
    }
    for (size_t i = 0; i+2 < back.Size(); i += 3) {
        Triangle piece{back[i],back[i+1],back[i+2]};
        if (Intersects(cone,piece,normal)) return true;
    }
    return false;
}

} // namespace gpg::collision
