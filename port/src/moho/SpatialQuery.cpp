#include "SpatialTreeInternals.h"
#include "DrawCull.h"
#include "Camera.h"
#include <cmath>

namespace Moho {
namespace {
using gpg::AxisAlignedBox;
using spatial::Bucket;
using spatial::Node;
using spatial::Storage;
using Results=SpatialTree::Results;

template<class T> void Append(gpg::fastvector<T>& out,const T& value) {
    if (out.mEnd!=out.mCapacity) *out.mEnd++=value;
    else out.InsertRange(out.mEnd,&value,&value+1);
}

struct NoCutoff {
    static bool Stop(const spatial::Item&) { return false; }
};

struct All : NoCutoff {
    static bool Visit(const AxisAlignedBox&) { return true; }
    static void Prepare(Bucket&) {}
    static bool Include(const spatial::Item&) { return true; }
};

struct Region : NoCutoff {
    explicit Region(const AxisAlignedBox& b) : box(b) {}
    const AxisAlignedBox& box;
    bool contains=false;
    bool Visit(const AxisAlignedBox& bounds) const {                            // 0x536890
        for (int i=0;i<3;++i) if (bounds.low[i]>box.high[i] || box.low[i]>bounds.high[i]) return false;
        return true;
    }
    void Prepare(Bucket& cell) {
        cell.Refresh();
        for (int i=0;i<3;++i)
            if (!(cell.bounds.low[i]>=box.low[i] && box.high[i]>=cell.bounds.high[i])) return;
        contains=true;
    }
    bool Include(const spatial::Item& item) const { return contains || Visit(item.bounds); }
};

struct RayQuery : NoCutoff {
    explicit RayQuery(const draw::Ray& r) : ray(r) {}
    const draw::Ray& ray;
    bool Visit(const AxisAlignedBox& bounds) const {
        auto copy=ray;
        return draw::ClipRay(copy,bounds);
    }
    static void Prepare(Bucket& cell) { cell.Refresh(); }
    bool Include(const spatial::Item& item) const { return Visit(item.bounds); }
};

// 0x5374a0 checks just the two opposite corners of the box.
bool Contains(const gpg::Sphere& sphere,const AxisAlignedBox& bounds) {
    auto distance=[&](gpg::Vector3 p) {
        auto d=p-sphere.center;
        return (d.z*d.z+d.y*d.y)+d.x*d.x;
    };
    float r2=sphere.radius*sphere.radius;
    return !(distance(bounds.low)>r2 || distance(bounds.high)>r2);
}

unsigned CornerIndex(gpg::Vector3 direction) {                                   // 0x537410
    return unsigned(std::signbit(direction.x)) | (unsigned(std::signbit(direction.y))<<1)
         | (unsigned(std::signbit(direction.z))<<2);
}
gpg::Vector3 Corner(const AxisAlignedBox& box,unsigned index) {                  // 0x537460
    return {index&1 ? box.high.x : box.low.x,index&2 ? box.high.y : box.low.y,
            index&4 ? box.high.z : box.low.z};
}

struct Visibility {
    const draw::Frustum* frustum;
    const gpg::Sphere* sphere;
    const gpg::Vector4* span;
    unsigned corner;
    uint32_t mask=frustum ? (1u<<(frustum->planes.size()&31))-1 : 0;
    bool inside=false;
    float threshold=0;

    bool Visit(const AxisAlignedBox& bounds) {
        if (sphere && !draw::Overlaps(bounds,*sphere)) return false;
        return !frustum || draw::Cull(*frustum,bounds,mask);
    }
    void Prepare(Bucket& b) {
        b.Refresh();
        inside=mask==0 && (!sphere || Contains(*sphere,b.bounds));
        if (span) {
            auto p=Corner(b.bounds,corner);
            threshold=((span->z*p.z+span->y*p.y)+span->x*p.x)+span->w;
        }
    }
    bool Stop(const spatial::Item& item) const {
        // This branch returns from the entire cell, including later layers.
        return span && item.order>0 && threshold>=item.order;
    }
    bool Include(const spatial::Item& item) const {
        if (inside) return true;
        if (sphere && !draw::Overlaps(item.bounds,*sphere)) return false;
        return !frustum || draw::Visible(*frustum,item.bounds,mask);
    }
};

// A query is copied at each branch. Plane masks reduced by one branch
// must stay local to its descendants.
template<class Filter>
void Search(Bucket& b,unsigned flags,Results& out,Filter filter) {
    if (b.EmptyFor(flags) || !filter.Visit(b.bounds)) return;
    filter.Prepare(b);
    for (int k=0;k<4;++k) if (flags&spatial::Layers[k])
        for (const auto& item:b.lists[k]) {
            if (filter.Stop(item)) return;
            if (filter.Include(item)) Append(out,item.object);
        }
}
template<class Filter>
void Search(Node& n,unsigned flags,Results& out,Filter filter) {
    if (n.EmptyFor(flags) || !filter.Visit(n.bounds)) return;
    for (int i=0;i<16;++i) {
        if (n.level) Search(n.children[i],flags,out,filter);
        else Search(n.cells[i],flags,out,filter);
    }
}
template<class Filter>
void Search(Storage& s,unsigned flags,Results& out,Filter filter) {
    for (auto& root:s.roots) if (root) Search(*root,flags,out,filter);
    Search(s.outside,flags,out,filter);
}

void ListBounds(const Node& n,gpg::fastvector<AxisAlignedBox>& out) {           // 0x534d50, 0x5346a0
    for (int i=0;i<16;++i) {
        if (n.level) ListBounds(n.children[i],out);
        else for (const auto& list:n.cells[i].lists)
            for (const auto& item:list) Append(out,item.bounds);
    }
}
} // namespace

bool SpatialTree::Empty() const {
    for (const auto& root:mStorage->roots) if (root && !root->EmptyFor(0)) return false;
    return !mStorage->outside.mask && mStorage->pending.empty();
}

std::size_t SpatialTree::Query(unsigned flags,Results& out) const {              // 0x534950, 0x533250
    Search(*mStorage,flags,out,All{});
    // Only this overload appends all entries waiting for their first bound.
    for (const auto& item:mStorage->pending) Append(out,item.object);
    return out.size();
}

std::size_t SpatialTree::Query(unsigned flags,const AxisAlignedBox& box,Results& out) const {
    Search(*mStorage,flags,out,Region{box});                                    // 0x5349b0, 0x533380
    return out.size();
}

std::size_t SpatialTree::Query(unsigned flags,const draw::Ray& ray,Results& out) const {
    Search(*mStorage,flags,out,RayQuery{ray});                                  // 0x534a40, 0x533610
    return out.size();
}

std::size_t SpatialTree::Query(const gpg::Sphere& sphere,Results& out) const {
    Search(*mStorage,0x100,out,Visibility{nullptr,&sphere,nullptr,0});             // 0x534b10, 0x5339f0
    return out.size();
}

std::size_t SpatialTree::Query(unsigned flags,const draw::Frustum& f,Results& out) const {
    Search(*mStorage,flags,out,Visibility{&f,nullptr,nullptr,0});                 // 0x534b80, 0x533d20
    return out.size();
}

std::size_t SpatialTree::QueryView(unsigned flags,const draw::Frustum& f,gpg::Vector3 direction,
                                   gpg::Vector4 span,const gpg::Sphere* limit,Results& out) const {
    // 0x534c00, 0x533f20 and 0x534ca0, 0x534250
    Search(*mStorage,flags,out,Visibility{&f,limit,&span,CornerIndex(direction)});
    return out.size();
}

std::size_t SpatialTree::QueryView(unsigned flags,const draw::Camera& camera,
                                   const gpg::Sphere* limit,Results& out) const { // 0x535100, 0x535170
    auto* z=camera.inverseView.row[2];
    return QueryView(flags,camera.world,{-z[0],-z[1],-z[2]},camera.scaled,limit,out);
}

void SpatialTree::DebugBounds(gpg::fastvector<AxisAlignedBox>& out) const {
    for (const auto& root:mStorage->roots) if (root) {
        ListBounds(*root,out);
        Append(out,root->bounds);
    }
    Append(out,mStorage->outside.bounds);
}

} // namespace Moho
