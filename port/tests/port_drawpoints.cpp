#include "drawpoints_fixture.h"
#include "../src/moho/DrawPoints.h"

namespace drawpoints {
using namespace Moho::draw;
struct Native {
    using Point=Point2;
    gpg::fastvector_n<Point,4> v;
    U Size() { return U(v.size()); }
    Point& At(U index) { return v[index]; }
    void Append(const Point& p) { AppendPoint(v,p); }
    void Insert(U pos,const Point* first,const Point* last) {
        InsertPoints(v,v.begin()+pos,first,last);
    }
    void Reset(U) { v.ResetStorage(); }
    void Trace() {
        std::printf(" %u/%u/%d ",Size(),U(v.capacity()),v.mStart==v.mOriginal);
        for (const auto& p:v) Print(p);
    }
    void Backward(Point* p,U n) { Check(CopyPointsBackward(p,p+n,p+n+2)==p+2); }
};
} // namespace drawpoints
int main(int argc,char** argv) { return drawpoints::Cases<drawpoints::Native>(argc,argv); }
