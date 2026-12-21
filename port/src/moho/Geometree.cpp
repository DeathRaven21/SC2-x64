#include "Geometree.h"
#include "DrawCull.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace Moho::draw {
namespace {
using Node=Geometree::Node;
using Range=Geometree::Range;
using Index=Geometree::Index;

void Refresh(Node& node,const Geometree::Mesh& mesh) {
    node.minVertex=~0u;
    node.maxVertex=0;
    for (Index j=0;j<node.triangles;++j) {
        for (Index k=0;k<3;++k) {
            Index i=mesh.GetIndex(node.firstIndex+3*j+k);
            node.minVertex=std::min(node.minVertex,i);
            node.maxVertex=std::max(node.maxVertex,i);
        }
    }
    if (node.left) Refresh(*node.left,mesh);
    if (node.right) Refresh(*node.right,mesh);
}

// 0x495700, 0x495850, 0x495960, 0x495b70, 0x495d30. The two vertex
// extrema at TLS +0x10 and +0xc are reset on every top-level entry.
// Keeping them on the call stack preserves the same traversal lifetime.
struct Query {
    const Frustum* frustum;
    const gpg::Sphere* sphere;
    Range* single;
    std::vector<Range>* ranges;
    Index mergeGap,minTriangles;
    Index low=~0u,high=0;

    void Include(const Node& n) {
        low=std::min(low,n.minVertex);
        high=std::max(high,n.maxVertex);
    }

    void Emit(const Node& n) {
        Index end=n.firstIndex+3*n.triangles;
        if (ranges && (ranges->empty() || n.firstIndex-ranges->back().endIndex>=mergeGap)) {
            ranges->push_back({n.minVertex,n.maxVertex,n.firstIndex,end});
            low=n.minVertex;
            high=n.maxVertex;
            return;
        }
        auto& r=single ? *single : ranges->back();
        Include(n);
        r.minVertex=low;
        r.maxVertex=high;
        r.firstIndex=std::min(r.firstIndex,n.firstIndex);
        r.endIndex=std::max(r.endIndex,end);
    }

    void Visit(const Node& n,Index mask) {
        bool leaf=n.renderLeaf || n.triangles<minTriangles;
        bool accepted=!sphere || Overlaps(n.box,*sphere);
        if (accepted && frustum) {
            if (!sphere && leaf) accepted=Visible(*frustum,n.box,mask);
            else accepted=Cull(*frustum,n.box,mask);
        }
        if (accepted) {
            if (leaf || (frustum && !mask)) Emit(n);
            else {
                if (n.left) Visit(*n.left,mask);
                if (n.right) Visit(*n.right,mask);
            }
        }
        // The vertex span includes intervening rejected geometry when a
        // later accepted node extends an existing contiguous index range.
        const Range* last=single;
        if (ranges && !ranges->empty()) last=&ranges->back();
        if (last && last->firstIndex<=n.firstIndex) Include(n);
    }

    void Run(const std::unique_ptr<Node>& root) {
        Index mask=frustum ? (1u<<(frustum->planes.size()&31))-1u : 0;
        if (root) Visit(*root,mask);
    }
};
} // namespace

Geometree::Index Geometree::Mesh::GetIndex(Index i) const {
    size_t offset=size_t(baseIndex)+i;
    if (!indices || offset>=indexCount) throw std::out_of_range("Geometree mesh index");
    return indices[offset];
}

bool Geometree::ReadNodes(const std::uint8_t*& cursor,const std::uint8_t* end) {
    // Each preorder record holds six floats, two bytes, four unaligned
    // words and two child flags. Never deserialize the original pointers.
    const auto* p=cursor;
    std::unique_ptr<Node> tree;
    std::vector<std::unique_ptr<Node>*> pending{&tree};
    while (!pending.empty()) {
        if (!p || !end || end-p<44) return false;
        auto& ptr=*pending.back();
        pending.pop_back();
        ptr=std::make_unique<Node>();
        Node& n=*ptr;
        auto read=[&](auto& x) { std::memcpy(&x,p,sizeof x); p+=sizeof x; };
        for (auto* v:{&n.box.low,&n.box.high}) {
            read(*v);
            for (int i=0;i<3;++i) (*v)[i]=gpg::LoadX87((*v)[i]);
        }
        n.renderLeaf=*p++;
        n.collisionLeaf=*p++;
        read(n.minVertex);
        read(n.maxVertex);
        read(n.firstIndex);
        read(n.triangles);
        if (p[1]) pending.push_back(&n.right);
        if (p[0]) pending.push_back(&n.left);
        p+=2;
    }
    root=std::move(tree);
    cursor=p;
    return true;
}

void Geometree::RefreshRanges() {
    if (root) Refresh(*root,mesh);
}

Geometree::Range Geometree::VisibleRange(const Frustum& f) const {
    Range out;
    Query{&f,nullptr,&out,nullptr,0,0}.Run(root);
    return out;
}

Geometree::Range Geometree::VisibleRange(const gpg::Sphere& s) const {
    Range out;
    Query{nullptr,&s,&out,nullptr,0,0}.Run(root);
    return out;
}

void Geometree::VisibleRanges(const Frustum& f,std::vector<Range>& out,Index gap,Index count) const {
    Query{&f,nullptr,nullptr,&out,gap,count}.Run(root);
}

void Geometree::VisibleRanges(const gpg::Sphere& s,std::vector<Range>& out,Index gap,Index count) const {
    Query{nullptr,&s,nullptr,&out,gap,count}.Run(root);
}

void Geometree::VisibleRanges(const gpg::Sphere& s,const Frustum& f,std::vector<Range>& out) const {
    Query{&f,&s,nullptr,&out,1500,250}.Run(root);
}

} // namespace Moho::draw
