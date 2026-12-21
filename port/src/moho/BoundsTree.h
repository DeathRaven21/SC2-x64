#pragma once
#include "DrawBounds.h"
#include <vector>

namespace Moho {
class SharedRandom;
}

namespace Moho::draw {

// A dynamic binary hierarchy. A branch uses its right child's key as
// its own. Moving a leaf can change the order seen by later queries.
class BoundsTree {
public:
    class Node {
        friend class BoundsTree;
    public:
        gpg::Vector3 Key() const { return key; }
        const gpg::AxisAlignedBox& Bounds() const { return box; }
        bool IsLeaf() const { return !child[0]; }
        bool Visible() const { return visible; }
        void* Object() const { return object; }
        const Node* Child(int index) const { return child[index]; }
        const Node* Parent() const { return parent; }
        int Index() const { return index; }
    private:
        Node()=default;
        Node(const Node&)=delete;
        Node& operator=(const Node&)=delete;
        gpg::Vector3 key{};
        gpg::AxisAlignedBox box{};
        Node* parent=nullptr;
        int index=-1;
        bool visible=true;
        Node* child[2]{};
        void* object=nullptr;
    };

    // An injected random source must outlive the tree. The default is
    // the original process-wide stream.
    explicit BoundsTree(SharedRandom* random=nullptr) : mRandom(random) {}
    ~BoundsTree();                                                             // 0x537690
    BoundsTree(const BoundsTree&)=delete;
    BoundsTree& operator=(const BoundsTree&)=delete;
    const Node* Root() const { return mRoot; }
    // Leaf references remain valid until Remove, Clear or destruction.
    Node& Add(void* object,const gpg::AxisAlignedBox&);                        // 0x5376c0
    void Update(Node&,const gpg::AxisAlignedBox&);                             // 0x537790
    void Remove(Node&);                                                        // 0x537910
    void Clear();                                                              // 0x537930

    void SetVisibility(const Frustum&,const gpg::Sphere* limit=nullptr);         // 0x537fd0, 0x538030
    using Results=std::vector<void*>;
    void Query(const gpg::AxisAlignedBox&,Results&,bool visibleOnly=false) const;
    void Query(const Box3f&,Results&,bool visibleOnly=false) const;
    void Query(const gpg::Sphere&,Results&,bool visibleOnly=false) const;
    void Query(const Frustum&,Results&) const;
    bool Intersects(const Frustum&) const;                                     // 0x5386d0
private:
    Node* mRoot=nullptr;
    SharedRandom* mRandom;
    void Insert(Node&,Node* branch);                                            // 0x537da0
    Node* Unlink(Node&);                                                       // 0x537cf0
    static void Refit(Node*);                                                  // 0x537eb0
    static void Propagate(Node*);
    static void Destroy(Node*);                                                // 0x537d70
    static void Mark(Node*,bool,const Frustum&,const gpg::Sphere*,unsigned);
};

int BoundsKeyDistance(gpg::Vector3 a,gpg::Vector3 b);                          // 0x537ad0
int CompareVectorBytes(const gpg::Vector3&,const gpg::Vector3&);               // 0x538810
bool EqualVectorBytes(const gpg::Vector3&,const gpg::Vector3&);                // 0x538870
Box3f AsBox3f(const gpg::AxisAlignedBox&);                                     // 0x538730

} // namespace Moho::draw
