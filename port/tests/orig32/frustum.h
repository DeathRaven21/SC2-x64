#pragma once
#include "orig32.h"
#include "../../include/gpg/Collision.h"
#include <type_traits>

namespace planes32 {
struct Pose { float q[4]; gpg::Vector3 position; };
struct Ray { gpg::Vector3 origin,direction; float minimum,maximum; };

template<class T>
struct Fast {
    static constexpr bool plane=std::is_same_v<T,gpg::Plane>;
    T *mStart,*mEnd,*mCapacity,*mOriginal;
    T storage[6];
    unsigned size() const {
        return plane ? Call(0x48fc10,{0,P(this)}) : unsigned(mEnd-mStart);
    }
    unsigned capacity() const { return unsigned(mCapacity-mStart); }
    const T& operator[](unsigned i) const {
        if (plane) return mStart[i];
        return *reinterpret_cast<const T*>(Call(0x49b910,{i,P(this)}));
    }
    void InsertRange(T* pos,const T* first,const T* last) {
        Call(plane?0x48efa0:0x48f460,{P(this)},{P(pos),P(first),P(last)});
    }
    void resize(unsigned n,const T& fill) {
        Call(plane?0x48fde0:0x49b870,{n},{P(this),P(&fill)});
    }
    void reserve(unsigned n) { Call(plane?0x48fda0:0x48f270,{n,P(this)}); }
    Fast& operator=(const Fast& src) {
        Call(plane?0x48f180:0x48f700,{0,0,0,0,0,P(this)},{P(&src)});
        return *this;
    }
};

struct Frustum {
    Fast<gpg::Plane> planes;
    Fast<gpg::Vector4> equations,negative,positive;
    Frustum() { Call(0x4900e0,{P(this)}); }
    Frustum(const Frustum& f) { Call(0x48f7f0,{0,0,0,0,0,P(&f)},{P(this)}); }
    Frustum& operator=(const Frustum&)=default;
    void Rebuild() { Call(0x49a700,{0,0,0,0,P(this)}); }
    void Reset() { Call(0x48fe80,{0,0,0,0,P(this)}); }
    ~Frustum() { Reset(); }
};
static_assert(sizeof(Frustum)==0x1c0 && sizeof(Pose)==28 && sizeof(Ray)==32);
} // namespace planes32
