#pragma once
#include "Collision.h"
#include <cstddef>

namespace gpg::collision {

// The allocation stores its capacity pointer directly before the first
// vertex. Both the prefix and the two pointers here widen on x64.
class VertexList {
    Vector3* first = nullptr;
    Vector3* last = nullptr;
    void* Block() const;
    void Reallocate(size_t capacity);
public:
    VertexList() = default; // 0xb8e040
    explicit VertexList(size_t size); // 0xb8e050
    ~VertexList(); // 0xb8e090
    VertexList(const VertexList&) = delete;
    VertexList& operator=(const VertexList&) = delete;
    void Clear() { last = first; } // 0xb8e0b0
    size_t Size() const { return first ? size_t(last-first) : 0; } // 0xb8e100
    size_t Capacity() const;
    Vector3& operator[](size_t i) { return first[i]; } // 0xb8e160
    const Vector3& operator[](size_t i) const { return first[i]; }
    void Grow(size_t count); // 0xb8e240
    void Append(Vector3 v) { Grow(1); last[-1] = v; } // 0xb8e170
    void ResizeSix(); // 0xb8e0c0
};

void ClipTriangle(const Triangle& t, const Plane& plane, VertexList& front, VertexList& back);
bool Intersects(const Cone& cone, float range, const Triangle& tri, Vector3 normal);

} // namespace gpg::collision
