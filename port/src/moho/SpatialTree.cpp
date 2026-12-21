#include "SpatialTreeInternals.h"
#include <algorithm>
#include <climits>
#include <cmath>
#include <stdexcept>

namespace Moho {
namespace spatial {
namespace {
constexpr int Size[]={16,64,256,1024};                                         // 0x1527724

int Layer(unsigned flags) {
    for (int i=0;i<4;++i) if (flags&Layers[i]) return i;
    throw std::invalid_argument("spatial entry has no layer");
}

int Grid(float position) {
    float cell=std::floor(position*0.0625f);
    return cell>=-0x1p31f && cell<0x1p31f ? int(cell) : INT_MIN;
}
bool Moved(gpg::Vector3 a,gpg::Vector3 b) {                                   // 0x532620
    return Grid(a.x)!=Grid(b.x) || Grid(a.z)!=Grid(b.z);
}

void Grow(gpg::AxisAlignedBox& b,const gpg::AxisAlignedBox& other) {
    for (int i=0;i<3;++i) {
        if (!(other.low[i]>b.low[i])) b.low[i]=other.low[i];
        if (other.high[i]>b.high[i]) b.high[i]=other.high[i];
    }
}
void Merge(gpg::AxisAlignedBox& b,const gpg::AxisAlignedBox& other) {
    // Packed MINPS and MAXPS take the second operand on a tie.
    for (int i=0;i<3;++i) {
        if (!(b.low[i]<other.low[i])) b.low[i]=other.low[i];
        if (!(b.high[i]>other.high[i])) b.high[i]=other.high[i];
    }
}

// 0x531ee0, 0x536ce0. Nonpositive keys ascend and precede positive
// keys, which descend. Place equal entries after the previous group.
bool Before(float order,const Item& other) {
    if (order<=0) return !(other.order<=0) || other.order>order;
    return !(other.order<=0) && order>other.order;
}
} // namespace

Bucket::~Bucket() {
    for (auto& list:lists) for (auto& item:list) {
        item.entry->mTree=nullptr;
        item.entry->mBucket=nullptr;
    }
}
Storage::~Storage() {
    for (auto& item:pending) item.entry->mTree=nullptr;
}

void Bucket::Expand(const gpg::AxisAlignedBox& added) {
    Grow(bounds,added);
    ++changes;
    if (parent) parent->Expand(bounds);
}
void Bucket::Refit() {
    bounds=Empty;
    for (const auto& list:lists) for (const auto& item:list) Merge(bounds,item.bounds);
    if (parent) parent->Refit();
    changes=0;
}

void Node::Build(Node* above,int depth,gpg::Rect2i area) {
    parent=above;
    rect=area;
    level=depth;
    if (depth==0) {
        cells=std::make_unique<Bucket[]>(16);
        for (int i=0;i<16;++i) cells[i].parent=this;
    } else {
        children=std::make_unique<Node[]>(16);
        int size=Size[depth];
        for (int i=0;i<16;++i) {
            int x=area.x0+(i%4)*size,z=area.y0+(i/4)*size;
            children[i].Build(this,depth-1,{x,z,x+size,z+size});
        }
    }
}
bool Node::EmptyFor(unsigned flags) const {
    for (int i=0;i<4;++i) {
        if (!flags ? counts[i]!=0 : (flags&Layers[i]) && counts[i]>0) return false;
    }
    return true;
}
Bucket& Node::Cell(float x,float z) {
    Node* n=this;
    for (;;) {
        const float size=float(Size[n->level]);
        const int pos=int((x-n->rect.x0)/size)+4*int((z-n->rect.y0)/size);
        if (!n->level) return n->cells[pos];
        n=&n->children[pos];
    }
}
void Node::Expand(const gpg::AxisAlignedBox& box) {
    for (auto* n=this;n;n=n->parent) Grow(n->bounds,box);
}
void Node::Count(int layer,int delta) {
    for (auto* n=this;n;n=n->parent) n->counts[layer]+=delta;
}
void Node::Refit() {
    for (auto* n=this;n;n=n->parent) {
        n->bounds=Empty;
        for (int i=0;i<16;++i)
            Merge(n->bounds,n->level ? n->children[i].bounds : n->cells[i].bounds);
    }
}
Bucket& Storage::Locate(gpg::Vector3 low) {
    int x=Grid(low.x),z=Grid(low.z);
    if (x<0 || z<0 || x>=cols || z>=rows) return outside;
    int i=int(low.x/Size[depth]),j=int(low.z/Size[depth]);
    // Only complete top-level tiles are built, even on a partial map.
    if (i>=4 || j>=4 || !roots[i+4*j]) return outside;
    return roots[i+4*j]->Cell(low.x,low.z);
}
} // namespace spatial

SpatialTree::SpatialTree() : mStorage(std::make_unique<spatial::Storage>()) {}
SpatialTree::~SpatialTree()=default;

void SpatialTree::Resize(int width,int height) {
    auto& s=*mStorage;
    if (width==s.width && height==s.height) return;
    s.width=width;
    s.height=height;
    s.cols=width/16;
    s.rows=height/16;
    s.roots={};
    if (width<=0 || height<=0) return;
    int extent=std::max(width,height);
    s.depth=extent<=256 ? 1 : extent<=1024 ? 2 : 3;
    int size=spatial::Size[s.depth];
    for (int i=0;i<16;++i) {
        int x=(i%4)*size,z=(i/4)*size;
        if (x+size>width || z+size>height) continue;
        s.roots[i]=std::make_unique<spatial::Node>();
        s.roots[i]->Build(nullptr,s.depth-1,{x,z,x+size,z+size});
    }
}

void SpatialTreeEntry::Attach(SpatialTree& tree,void* object,unsigned flags) {
    spatial::Layer(flags);
    Detach();
    auto& pending=tree.mStorage->pending;
    mSlot=pending.insert(pending.end(),{{},flags,0,object,this});
    mTree=&tree;
}
void SpatialTreeEntry::Attach(SpatialTree& tree,void* object,unsigned flags,const gpg::AxisAlignedBox& box) {
    Attach(tree,object,flags);
    Update(box);
}

void SpatialTreeEntry::Insert(spatial::Bucket& bucket,spatial::Item item) {       // 0x532ec0
    int layer=spatial::Layer(item.flags);
    auto& list=bucket.lists[layer];
    auto pos=std::upper_bound(list.begin(),list.end(),item.order,spatial::Before);
    mSlot=list.insert(pos,item);
    mBucket=&bucket;
    bucket.mask|=spatial::Layers[layer];
    bucket.Expand(item.bounds);
    if (bucket.parent) bucket.parent->Count(layer,1);
}

void SpatialTreeEntry::Detach() {
    if (!mTree) return;
    if (mBucket) {                                                            // 0x533090
        int layer=spatial::Layer(mSlot->flags);
        auto& list=mBucket->lists[layer];
        list.erase(mSlot);
        ++mBucket->changes;
        // 0x5330d1 clears 0x800 when the last 0x100 entry is removed.
        if (list.empty()) mBucket->mask&=~(layer==0 ? 0x800u : spatial::Layers[layer]);
        if (mBucket->parent) mBucket->parent->Count(layer,-1);
    } else mTree->mStorage->pending.erase(mSlot);
    mBucket=nullptr;
    mTree=nullptr;
}
void SpatialTreeEntry::Update(const gpg::AxisAlignedBox& box) {
    if (!mTree) throw std::logic_error("detached spatial entry");
    if (mBucket && !spatial::Moved(mSlot->bounds.low,box.low)) {
        mSlot->bounds=box;
        mBucket->Expand(box);
        return;
    }
    auto* tree=mTree;
    auto item=*mSlot;
    item.bounds=box;
    Detach();
    Insert(tree->mStorage->Locate(box.low),item);
    mTree=tree;
}
void SpatialTreeEntry::SetOrder(float order) {
    if (!mTree) throw std::logic_error("detached spatial entry");
    if (mBucket) {
        auto* tree=mTree;
        auto* bucket=mBucket;
        auto item=*mSlot;
        item.order=order;
        Detach();
        Insert(*bucket,item);
        mTree=tree;
    } else {
        mSlot->order=order;
        auto& pending=mTree->mStorage->pending;
        pending.splice(pending.end(),pending,mSlot);
    }
}
void SpatialTreeEntry::Refit() {
    if (mBucket) mBucket->Refit();
}

} // namespace Moho
