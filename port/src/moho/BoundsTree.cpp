#include "BoundsTree.h"
#include "SharedRandom.h"
#include "BoxContact.h"
#include "DrawCull.h"
#include <algorithm>
#include <cstring>
#include <memory>

namespace Moho::draw {
using gpg::AxisAlignedBox;
using gpg::Vector3;
namespace {
int Bit(float a,float b) {
    unsigned x,y;
    std::memcpy(&x,&a,4);
    std::memcpy(&y,&b,4);
    const unsigned mask=x^y;
    return mask ? 31-__builtin_clz(mask) : -1;
}
AxisAlignedBox Join(AxisAlignedBox a,const AxisAlignedBox& b) {
    for (int i=0;i<3;++i) {
        if (!(b.low[i]>a.low[i])) a.low[i]=b.low[i];
        if (b.high[i]>a.high[i]) a.high[i]=b.high[i];
    }
    return a;
}
bool Contains(const AxisAlignedBox& box,Vector3 p) {
    for (int i=0;i<3;++i) if (!(p[i]>=box.low[i] && box.high[i]>=p[i])) return false;
    return true;
}
} // namespace

// Most significant differing bit of interleaved X,Y,Z raw float bits.
int BoundsKeyDistance(Vector3 a,Vector3 b) {
    return std::max({3*Bit(a.x,b.x)+2,3*Bit(a.y,b.y)+1,3*Bit(a.z,b.z)});
}
int CompareVectorBytes(const Vector3& a,const Vector3& b) {
    int v=std::memcmp(&a,&b,12);
    return (v>0)-(v<0);
}
bool EqualVectorBytes(const Vector3& a,const Vector3& b) {
    return CompareVectorBytes(a,b)==0;
}

BoundsTree::~BoundsTree() { Clear(); }
void BoundsTree::Destroy(Node* n) {
    if (!n) return;
    Destroy(n->child[0]);
    Destroy(n->child[1]);
    delete n;
}
void BoundsTree::Clear() {
    Destroy(mRoot);
    mRoot=nullptr;
}

BoundsTree::Node& BoundsTree::Add(void* object,const AxisAlignedBox& box) {
    std::unique_ptr<Node> leaf(new Node);
    leaf->box=box;
    leaf->key=box.Center();
    leaf->object=object;
    Insert(*leaf,mRoot ? new Node : nullptr);
    return *leaf.release();
}
void BoundsTree::Insert(Node& leaf,Node* branch) {
    if (!mRoot) {
        mRoot=&leaf;
        leaf.parent=nullptr;
        leaf.index=-1;
        delete branch;
        return;
    }
    Node** slot=&mRoot;
    int right=mRoot->IsLeaf() ? -1 : BoundsKeyDistance(leaf.key,mRoot->child[1]->key);
    while (!(*slot)->IsLeaf()) {
        Node* p=*slot;
        int left=BoundsKeyDistance(leaf.key,p->child[0]->key);
        if (right>left) {
            slot=&p->child[0];
            right=left;
        } else if (right<left) slot=&p->child[1];
        else if (left==0) {
            auto& random=mRandom ? *mRandom : SharedRandom::Get();
            slot=&p->child[random.Bit()];
        } else break;
    }
    // 0x537b80 inserts a branch above the old subtree. Its right
    // child keeps the previous key, even if that child is a leaf.
    Node* old=*slot;
    branch->visible=true;
    branch->parent=old->parent;
    branch->index=old->index;
    branch->key=old->key;
    branch->child[0]=&leaf;
    branch->child[1]=old;
    leaf.parent=old->parent=branch;
    leaf.index=0;
    old->index=1;
    *slot=branch;
    branch->box=Join(leaf.box,old->box);
    for (auto* p=branch->parent;p;p=p->parent) p->box=Join(leaf.box,p->box);
}

void BoundsTree::Refit(Node* n) {
    while (n) {
        auto old=n->box;
        n->box=Join(n->child[0]->box,n->child[1]->box);
        if (EqualVectorBytes(n->box.low,old.low) && EqualVectorBytes(n->box.high,old.high)) break;
        n=n->parent;
    }
}
void BoundsTree::Propagate(Node* n) {
    while (n->index==1) {
        n->parent->key=n->key;
        n=n->parent;
    }
}
BoundsTree::Node* BoundsTree::Unlink(Node& leaf) {
    Node* branch=leaf.parent;
    if (!branch) {
        mRoot=nullptr;
        return nullptr;
    }
    auto* other=branch->child[1-leaf.index];
    other->parent=branch->parent;
    other->index=branch->index;
    if (other->parent) other->parent->child[other->index]=other;
    else mRoot=other;
    Refit(other->parent);
    if (leaf.index==1) Propagate(other);
    return branch;
}
void BoundsTree::Remove(Node& leaf) {
    delete Unlink(leaf);
    delete &leaf;
}
void BoundsTree::Update(Node& leaf,const AxisAlignedBox& box) {
    leaf.box=box;
    auto* branch=leaf.parent;
    if (!branch) return;
    if (!Contains(box,leaf.key)) {
        leaf.key=box.Center();
        if (!branch->parent) branch->key=branch->child[1]->key;
        else {
            const auto* peer=branch->child[1-leaf.index];
            const auto* adjacent=branch->parent->child[1-branch->index];
            int distance=BoundsKeyDistance(leaf.key,peer->key);
            int upper=BoundsKeyDistance(peer->key,adjacent->key);
            int lower=peer->IsLeaf() ? -1 : BoundsKeyDistance(peer->child[0]->key,peer->child[1]->key);
            if (distance!=-1 && (distance<=lower || distance>=upper)) {
                auto* saved=Unlink(leaf);
                Insert(leaf,saved);
                return;
            }
            Propagate(&leaf);
        }
    }
    Refit(branch);
}

Box3f AsBox3f(const AxisAlignedBox& b) {
    return {b.Center(),{{1,0,0},{0,1,0},{0,0,1}},(b.high-b.low)*0.5f};
}
void BoundsTree::Mark(Node* node,bool active,const Frustum& f,const gpg::Sphere* sphere,unsigned mask) {
    node->visible=active && (!sphere || Overlaps(node->box,*sphere)) && Cull(f,node->box,mask);
    if (node->IsLeaf()) return;
    Mark(node->child[0],node->visible,f,sphere,mask);
    Mark(node->child[1],node->visible,f,sphere,mask);
}
void BoundsTree::SetVisibility(const Frustum& f,const gpg::Sphere* sphere) {
    if (mRoot) Mark(mRoot,true,f,sphere,(1u<<(f.planes.size()&31))-1);
}

namespace {
template<class Test>
void Collect(const BoundsTree::Node* n,BoundsTree::Results& results,bool visibleOnly,const Test& test) {
    while (n && (!visibleOnly || n->Visible()) && test(n->Bounds())) {
        if (n->IsLeaf()) {
            results.push_back(n->Object());
            return;
        }
        Collect(n->Child(0),results,visibleOnly,test);
        n=n->Child(1);
    }
}
bool Any(const BoundsTree::Node* n,const Frustum& f) {
    while (n && Visible(f,n->Bounds())) {
        if (n->IsLeaf() || Any(n->Child(0),f)) return true;
        n=n->Child(1);
    }
    return false;
}
} // namespace

void BoundsTree::Query(const AxisAlignedBox& box,Results& out,bool visibleOnly) const { // 0x5380b0, 0x5383d0
    Collect(mRoot,out,visibleOnly,[&](const AxisAlignedBox& b) {
        for (int i=0;i<3;++i) if (box.low[i]>b.high[i] || b.low[i]>box.high[i]) return false;
        return true;
    });
}
void BoundsTree::Query(const Box3f& box,Results& out,bool visibleOnly) const {    // 0x538120, 0x538460
    Collect(mRoot,out,visibleOnly,[&](const AxisAlignedBox& b) {
        BoxContact contact;
        return Contact(AsBox3f(b),box,contact);
    });
}
void BoundsTree::Query(const gpg::Sphere& s,Results& out,bool visibleOnly) const { // 0x538280, 0x5385d0
    Collect(mRoot,out,visibleOnly,[&](const AxisAlignedBox& b) { return Overlaps(b,s); });
}
void BoundsTree::Query(const Frustum& f,Results& out) const {                     // 0x538370
    Collect(mRoot,out,false,[&](const AxisAlignedBox& b) { return Visible(f,b); });
}
bool BoundsTree::Intersects(const Frustum& f) const { return Any(mRoot,f); }

} // namespace Moho::draw
