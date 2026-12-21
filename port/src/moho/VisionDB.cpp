#include "VisionDB.h"
#include <vector>

namespace Moho {
namespace {
bool Encloses(const draw::Circle2f& outer,const draw::Circle2f& inner) {
    const auto d=inner.center-outer.center;
    const float margin=outer.radius-inner.radius;
    return outer.radius>=inner.radius && d.x*d.x+d.y*d.y<=margin*margin;
}

float Length(draw::Point2 p) {
    return float(draw::Sqrt(p.x*p.x+p.y*p.y));
}
}

bool VisionDB::Node::Contains(const Node& child) const {
    return Encloses(from,child.from) && Encloses(to,child.to);
}

VisionDB::Circle VisionDB::Node::Interpolate(float t) const {
    const auto d=to.center-from.center;
    return {{from.center.x+d.x*t,from.center.y+d.y*t},from.radius+(to.radius-from.radius)*t};
}

void VisionDB::Node::Append(Node& node) {
    Node** tail=&children;
    while (*tail) tail=&(*tail)->next;
    *tail=&node;
    node.parent=this;
}

void VisionDB::Node::Detach() {
    Node** link=&parent->children;
    while (*link!=this) link=&(*link)->next;
    *link=next;

    // Promoted children follow all remaining siblings in their original order.
    if (children) {
        parent->Append(*children);
        for (Node* n=children->next;n;n=n->next) n->parent=parent;
    }
    parent=children=next=nullptr;
}

void VisionDB::Node::Attach(Node& root) {
    Node* enclosing=&root;
    while (enclosing->Contains(*this)) {
        Node* child=enclosing->children;
        while (child && !child->Contains(*this)) child=child->next;
        if (!child) break;
        enclosing=child;
    }
    enclosing->Append(*this);
}

// Stable blocks and a FIFO of unused nodes. A released node uses its own
// sibling link for the queue, keeping handle destruction allocation-free.
struct VisionDB::Pool {
    static constexpr std::size_t BlockSize=500;
    std::vector<std::unique_ptr<Node[]>> blocks;
    Node *head=nullptr,*tail=nullptr,*root=nullptr;

    Node& Acquire(Circle from,Circle to,bool dynamic) {                        // 0xa1b5b0
        if (!head) {
            blocks.push_back(std::make_unique<Node[]>(BlockSize));
            for (std::size_t i=0;i<BlockSize;++i) Release(blocks.back()[i]);
        }
        Node& n=*head;
        head=n.next;
        if (!head) tail=nullptr;
        n.next=nullptr;
        n.dynamic=dynamic;
        n.from=from;
        n.to=to;
        return n;
    }

    void Release(Node& n) {                                                   // 0xa1b7a0
        n.dynamic=n.allied=false;
        if (tail) tail->next=&n;
        else head=&n;
        tail=&n;
    }

    void Subdivide(Node& parent,Point half,unsigned depth) {                   // 0xa1bc60
        if (depth==0) return;
        const Point offset{half.x*.5f,half.y*.5f};
        const float radius=Length(offset);
        for (float x:{-offset.x,offset.x}) for (float y:{-offset.y,offset.y}) {
            const Circle c{{parent.from.center.x+x,parent.from.center.y+y},radius};
            Node& child=Acquire(c,c,false);
            parent.Append(child);
            Subdivide(child,offset,depth-1);
        }
    }
};

VisionDB::VisionDB(float width,float height) : mPool(std::make_shared<Pool>()) {
    const Point half{width*.5f,height*.5f};
    const Circle c{half,2*Length(half)};
    mPool->root=&mPool->Acquire(c,c,false);
    mPool->Subdivide(*mPool->root,half,1);
}

VisionDB::~VisionDB()=default;
const VisionDB::Node& VisionDB::Root() const { return *mPool->root; }
std::size_t VisionDB::Capacity() const { return mPool->blocks.size()*Pool::BlockSize; }

std::unique_ptr<VisionDB::Handle> VisionDB::Create(Point from,Point to) {
    return std::unique_ptr<Handle>(new Handle(mPool,from,to));
}

VisionDB::Handle::Handle(const std::shared_ptr<Pool>& pool,Point from,Point to)
    : mOwner(pool),mNode(&pool->Acquire({from,0},{to,0},true)) {
    mNode->Attach(*pool->root);
}

VisionDB::Handle::~Handle() {
    if (auto pool=mOwner.lock()) {
        mNode->Detach();
        pool->Release(*mNode);
    }
}

void VisionDB::Handle::Update(Point from,Point to,float radius,bool allied) {
    if (auto pool=mOwner.lock()) {
        mNode->allied=allied;
        mNode->from={from,radius};
        mNode->to={to,radius};
        if (!mNode->parent->Contains(*mNode)) {
            mNode->Detach();
            mNode->Attach(*pool->root);
        }
    }
}

void VisionDB::Collect(Circles& output,float t) const { Collect(output,t,nullptr); }
void VisionDB::Collect(Circles& output,float t,const draw::Box2f& box) const { Collect(output,t,&box); }

void VisionDB::Collect(Circles& output,float t,const draw::Box2f* box) const {
    // Traverse in sibling order without recursing through chains of coincident
    // units. An allied circle already covers the vision of all its children.
    const Node* n=&Root();
    while (n) {
        const Circle c=n->Interpolate(t);
        if (!box || draw::IntrBox2Circle2(*box,c).Test()) {
            if (n->dynamic && n->allied) {
                output.InsertRange(output.end(),&c,&c+1);                    // 0xa1c3a0
            } else if (n->children) {
                n=n->children;
                continue;
            }
        }
        while (n && !n->next) n=n->parent;
        if (n) n=n->next;
    }
}

} // namespace Moho
