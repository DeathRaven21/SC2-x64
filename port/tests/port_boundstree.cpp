#include "../src/moho/BoundsTree.h"
#include "../src/moho/SharedRandom.h"
#include "boundstree_fixture.h"

namespace tree {
using namespace Moho;
using namespace Moho::draw;
struct Native {
    SharedRandom random{Seconds,Ticks};
    BoundsTree db{&random};
    BoundsTree::Node* nodes[Slots]{};
    void Clear() {
        db.Clear();
        for (auto& slot:nodes) slot=nullptr;
    }
    static gpg::AxisAlignedBox Convert(const Box& b) {
        return {{b.low.x,b.low.y,b.low.z},{b.high.x,b.high.y,b.high.z}};
    }
    bool Has(int k) const { return nodes[k]!=nullptr; }
    U Next() { return random.Next(); }
    void Add(int k,const Box& b) { nodes[k]=&db.Add(nodes+k,Convert(b)); }
    void Remove(int k) { db.Remove(*nodes[k]); nodes[k]=nullptr; }
    void Update(int k,const Box& b) { db.Update(*nodes[k],Convert(b)); }
    U Id(void* obj) const { return U(static_cast<BoundsTree::Node**>(obj)-nodes)+1; }
    void Node(const BoundsTree::Node* node,const BoundsTree::Node* parent,int index,Digest& h) {
        Check(node->Parent()==parent && node->Index()==index);
        auto key=node->Key();
        h.Data(&key,3);
        h.Data(&node->Bounds(),6);
        h.Add(U(node->IsLeaf())+256*U(node->Visible()));
        if (node->IsLeaf()) {
            U id=Id(node->Object());
            h.Add(id);
            Check(id && id<=Slots && nodes[id-1]==node);
        } else {
            Node(node->Child(0),node,0,h);
            Node(node->Child(1),node,1,h);
        }
    }
    void Show() {
        Digest h;
        if (db.Root()) Node(db.Root(),nullptr,-1,h);
        std::printf(" %08x",h.word);
    }
    void Queries(const Box& box,const Obb& obb,const gpg::Sphere& sphere,const gpg::Plane* planes,int n,int i) {
        Frustum f;
        f.planes.InsertRange(f.planes.mStart,planes,planes+n);
        f.Rebuild();
        if (i%3==0) db.SetVisibility(f);
        if (i%3==1) db.SetVisibility(f,&sphere);
        BoundsTree::Results results;
        auto emit=[&]() {
            Digest h;
            for (auto* p:results) h.Add(Id(p));
            std::printf(" %08x",h.word);
            results.clear();
        };
        auto aabb=Convert(box);
        Box3f ob{obb.center,{obb.axes[0],obb.axes[1],obb.axes[2]},obb.extent};
        db.Query(aabb,results); emit();
        db.Query(ob,results); emit();
        db.Query(sphere,results); emit();
        db.Query(f,results); emit();
        db.Query(aabb,results,true); emit();
        db.Query(ob,results,true); emit();
        db.Query(sphere,results,true); emit();
        std::printf(" %u",unsigned(db.Intersects(f)));
        auto local=AsBox3f(aabb);
        Digest h;
        h.Data(&local,15);
        std::printf(" %08x %u",h.word,unsigned(EqualVectorBytes(aabb.low,aabb.high)));
    }
};
} // namespace tree
int main(int argc,char** argv) {
    return tree::BoundsTreeRun<tree::Native>(argc>1 ? std::atoi(argv[1]) : 4096);
}
