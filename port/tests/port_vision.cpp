#include "vision_fixture.h"
#include "../src/moho/VisionDB.h"

namespace visiontest {
using Moho::VisionDB;
struct Native {
    using Point=VisionDB::Point;
    using Box=Moho::draw::Box2f;
    using Circle=VisionDB::Circle;
    struct Output : gpg::fastvector_n<Circle,2> {
        void Dump() const {
            Print(U(size())); Print(U(capacity()));
            for (const auto& c:*this) Print(c);
        }
    };

    VisionDB db;
    std::array<std::unique_ptr<VisionDB::Handle>,520> handles{};
    Native(float width,float height,U) : db(width,height) {}
    const auto* Root() const { return &db.Root(); }
    unsigned Capacity() const { return unsigned(db.Capacity()); }
    unsigned Live() const {
        unsigned n=0;
        for (const auto& h:handles) if (h) ++n;
        return n;
    }
    const auto* Slot(U i) const { return handles[i]->Get(); }
    void Create(U i,Point a,Point b) {
        handles[i]=db.Create(a,b);
        const auto* n=handles[i]->Get();
        Check(n && n->dynamic && !n->allied && n->from.center.x==a.x && n->to.center.y==b.y);
    }
    void Move(U i,Point a,Point b,float radius,bool ally) { handles[i]->Update(a,b,radius,ally); }
    void Release(U i) { handles[i].reset(); }
    void Query(float t,const Box& box) const {
        Output out;
        db.Collect(out,t,box);
        out.Dump();
        db.Collect(out,t);
        out.Dump();
    }
    void Grow() {
        Output out;
        Circle circles[7]{};
        for (unsigned i=0;i<7;++i) circles[i].radius=float(i);
        auto insert=[&](unsigned offset,unsigned first,unsigned last) {
            out.InsertRange(out.begin()+offset,circles+first,circles+last);
            out.Dump();
        };
        insert(0,0,4);
        insert(2,4,5);
        insert(1,5,6);
        insert(5,2,4);
    }
    void Clear() { handles={}; }
};
} // namespace visiontest

int main(int argc,char** argv) {
    std::unique_ptr<Moho::VisionDB::Handle> survivor;
    {
        Moho::VisionDB db(256,256);
        survivor=db.Create({},{});
    }
    visiontest::Check(!survivor->Get());
    survivor->Update({},{},1,true);
    visiontest::Cases<visiontest::Native>(argc,argv);
}
