#include "GeometreeBuild.h"
#include "GeometreeCache.h"
#include "GeometreeCollision.h"
#include "gpg/Log.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <stdexcept>

namespace Moho::draw {
using gpg::AxisAlignedBox;
using gpg::Triangle;
using gpg::Vector3;
using Index=Geometree::Index;

GeometreeSplit::GeometreeSplit(const AxisAlignedBox& box,Index mode)
    : left(box),right(box) {
    if (mode>=9) return;
    constexpr float ratios[]={.5f,.25f,.75f};
    int axis=int(mode/3);
    float start=box.low[axis];
    float split=(box.high[axis]-start)*ratios[mode%3]+start;
    left.high[axis]=right.low[axis]=split;
}

namespace {
using Node=Geometree::Node;
using Indices=std::vector<Index>;

Triangle Face(const Vector3* positions,size_t count,const Index* corners) {
    if (!positions || corners[0]>=count || corners[1]>=count || corners[2]>=count)
        throw std::out_of_range("Geometree position");
    return {positions[corners[0]],positions[corners[1]],positions[corners[2]]};
}

AxisAlignedBox Expand(const AxisAlignedBox& box) {
    constexpr Vector3 pad{.001f,.001f,.001f};
    return {box.low-pad,box.high+pad};
}

float DotXZY(Vector3 a,Vector3 b) {
    return a.x*b.x+a.z*b.z+a.y*b.y;
}

// Scoring and actual subdivision accumulate the components in different orders.
template<bool reverse>
double Magnitude(Vector3 v) {
    return Sqrt(reverse ? v.DotReverse(v) : DotXZY(v,v));
}

template<bool scoring>
Vector3 Normal(const Triangle& t) {
    auto n=Cross(t.b-t.a,t.c-t.a);
    double length=Magnitude<scoring>(n);
    return length>1.e-6f ? n*(1.f/float(length)) : Vector3{};
}

struct Center {
    Vector3 weighted{};
    float total=0;

    template<bool root> void Add(const Triangle& t) {
        // The first two sides round to float. The third stays on the x87
        // stack through the half-perimeter and Heron's formula.
        float bc=float(Magnitude<root>(t.b-t.c));
        float ac=float(Magnitude<root>(t.c-t.a));
        double ab=Magnitude<root>(t.b-t.a);
        double half=(double(ac)+bc+ab)*.5;
        float area=float(std::sqrt((half-ac)*(half-bc)*(half-ab)*half));
        weighted=(t.a+t.b+t.c)*(1.f/3.f)*area+weighted;
        total=area+total;
    }

    Vector3 Get() const {
        return total==0 ? Vector3{FLT_MAX,FLT_MAX,FLT_MAX} : weighted*(1.f/total);
    }
};

bool Tiny(Vector3 v) {
    return std::fabs(v.x)<.0001f && std::fabs(v.y)<.0001f && std::fabs(v.z)<.0001f;
}
} // namespace

Index GeometreeSplit::Imbalance(const Vector3* positions,size_t count,const Indices& indices) const {
    auto a=Expand(left),b=Expand(right);
    Index l=0,r=0;
    for (size_t i=0;i<indices.size()/3;++i) {
        auto face=Face(positions,count,indices.data()+3*i);
        auto normal=Normal<true>(face);
        if (Intersects(a,face,normal)) ++l;
        else if (Intersects(b,face,normal)) ++r;
    }
    return l>r ? l-r : r-l;
}

namespace {

struct Group {
    Indices indices;
    Vector3 normals{};
    Center center;

    explicit Group(size_t capacity) { indices.reserve(capacity); }

    void Add(const Index* corners,const Triangle& face,Vector3 normal) {
        indices.insert(indices.end(),corners,corners+3);
        normals=normal+normals;
        center.Add<false>(face);
    }

    float Priority(Vector3 centroid) const {
        auto n=normals*(1.f/float(indices.size()/3));
        Normalize(n);
        return DotXZY(center.Get()-centroid,n);
    }
};

struct Builder {
    Geometree& tree;
    const Vector3* positions;
    size_t count;
    Indices& output;
    GeometreeCache cache;

    void Bounds(Node& node,const Indices& indices) const {                      // 0x4922c0
        node.triangles=Index(indices.size()/3);
        node.minVertex=node.firstIndex=~0u;
        node.maxVertex=0;
        auto& box=node.box;
        box={{FLT_MAX,FLT_MAX,FLT_MAX},{-FLT_MAX,-FLT_MAX,-FLT_MAX}};
        for (auto v:indices) {
            node.minVertex=std::min(node.minVertex,v);
            node.maxVertex=std::max(node.maxVertex,v);
            for (int j=0;j<3;++j) {
                // Equal low coordinates take the new value, high keeps the old one.
                box.low[j]=std::min(positions[v][j],box.low[j]);
                box.high[j]=std::max(box.high[j],positions[v][j]);
            }
        }
    }

    GeometreeSplit Choose(const Node& node,const Indices& indices) const {       // 0x4923b0
        Index best=9,score=~0u;
        for (Index mode=0;mode<9 && score>1;++mode) {
            auto d=GeometreeSplit(node.box,mode).Imbalance(positions,count,indices);
            if (d<score) { score=d; best=mode; }
        }
        return {node.box,best};
    }

    void Emit(Node& node,const Indices& indices) {
        node.renderLeaf=node.collisionLeaf=1;
        node.firstIndex=Index(output.size());
        cache.Append(positions,count,indices,output);
    }

    void Divide(Node& node,const Indices& indices) {                            // 0x491330
        auto split=Choose(node,indices);
        float diagonal=float(Length(node.box.high-node.box.low));
        if (node.triangles<=tree.collisionThreshold && !(diagonal>tree.maxDiagonal)) {
            Emit(node,indices);
            return;
        }
        node.renderLeaf=node.triangles<tree.renderThreshold && diagonal<tree.maxDiagonal;
        // Both children initially inherit the parent bounds (0x492260).
        // The final bounds are recomputed from their assigned triangles.
        Group l(indices.size()),r(indices.size());
        auto a=Expand(split.left),b=Expand(split.right);
        for (size_t i=0;i<node.triangles;++i) {
            const Index* corners=indices.data()+i*3;
            auto face=Face(positions,count,corners);
            auto normal=Normal<false>(face);
            if (Intersects(a,face,normal)) l.Add(corners,face,normal);
            else if (Intersects(b,face,normal)) r.Add(corners,face,normal);
        }
        if (l.indices.empty() || r.indices.empty()) {
            node.left.reset();
            node.right.reset();
            Emit(node,indices);
            return;
        }
        if (l.Priority(tree.centroid)<r.Priority(tree.centroid))
            l.indices.swap(r.indices);
        node.left=std::make_unique<Node>();
        node.right=std::make_unique<Node>();
        Bounds(*node.left,l.indices);
        Bounds(*node.right,r.indices);
        Divide(*node.left,l.indices);
        Divide(*node.right,r.indices);
        node.firstIndex=std::min(node.left->firstIndex,node.right->firstIndex);
    }
};

} // namespace

bool BuildGeometree(Geometree& tree,const Vector3* positions,size_t count,
                    const Index* indices,size_t indexCount,Indices& output) {
    if (!indices && indexCount>=3) throw std::invalid_argument("Geometree indices");
    if (!tree.root) tree.root=std::make_unique<Node>();
    Center center;
    Indices accepted;
    for (size_t i=0;i<indexCount/3;++i) {
        const Index* corners=indices+i*3;
        auto t=Face(positions,count,corners);
        auto ab=t.b-t.a,ac=t.c-t.a;
        if (Tiny(Cross(ab,ac)) || Tiny(ab) || Tiny(ac) || Tiny(t.c-t.b)) {
            gpg::LOG_Printf("Degenerate triangle detected while building Geometree!!!  Triangle will be ignored\n");
            continue;
        }
        accepted.insert(accepted.end(),corners,corners+3);
        center.Add<true>(t);
    }
    Builder builder{tree,positions,count,output,{}};
    builder.Bounds(*tree.root,accepted);
    tree.centroid=center.Get();
    builder.Divide(*tree.root,accepted);
    return true;
}

} // namespace Moho::draw
