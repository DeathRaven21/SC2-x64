#pragma once
#include "BoxCircle.h"
#include "gpg/fastvector.h"
#include <memory>

namespace Moho {

// User-side vision coverage between two consecutive simulation samples.
class VisionDB {
    struct Pool;
public:
    using Point=draw::Point2;
    using Circle=draw::Circle2f;
    using Circles=gpg::fastvector<Circle>;

    struct Node {                                                             // 0xa1b720
        const Node* Parent() const { return parent; }
        const Node* FirstChild() const { return children; }
        const Node* NextSibling() const { return next; }
        bool Contains(const Node&) const;                                     // 0xa1b510
        Circle Interpolate(float fraction) const;

        bool dynamic=false,allied=false;
        Circle from{},to{};
    private:
        friend class VisionDB;
        Node *parent=nullptr,*children=nullptr,*next=nullptr;
        void Append(Node&);                                                   // 0xa1b470
        void Detach();                                                        // 0xa1b490
        void Attach(Node&);                                                   // 0xa1bee0
    };

    class Handle {
    public:
        ~Handle();                                                           // 0xa1ba20, 0xa1b9e0
        Handle(const Handle&)=delete;
        Handle& operator=(const Handle&)=delete;
        void Update(Point from,Point to,float radius,bool allied);             // 0xaaae60
        const Node* Get() const { return mOwner.expired() ? nullptr : mNode; }
    private:
        friend class VisionDB;
        Handle(const std::shared_ptr<Pool>&,Point from,Point to);
        std::weak_ptr<Pool> mOwner;
        Node* mNode;
    };

    VisionDB(float width,float height);                                       // 0xa1ba50, 0xa1bac0
    ~VisionDB();                                                              // 0xa1baa0
    VisionDB(const VisionDB&)=delete;
    VisionDB& operator=(const VisionDB&)=delete;
    std::unique_ptr<Handle> Create(Point from,Point to);                        // 0xa1bb90
    const Node& Root() const;
    std::size_t Capacity() const;
    void Collect(Circles&,float fraction) const;                               // 0xa1bc40, 0xa1c1b0
    void Collect(Circles&,float fraction,const draw::Box2f&) const;           // 0xa1bc20, 0xa1c060

private:
    std::shared_ptr<Pool> mPool;
    void Collect(Circles&,float fraction,const draw::Box2f*) const;
};

} // namespace Moho
