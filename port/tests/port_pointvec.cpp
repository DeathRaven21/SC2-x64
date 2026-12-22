#include "pointvec_fixture.h"
#include "../src/moho/PointVector.h"

namespace pointvec {
using namespace Moho;
struct Native {
    point_vector::Points points;
    static Vector2f Value(Point p) {
        Vector2f v;
        static_assert(sizeof(v)==sizeof(p));
        std::memcpy(&v,&p,sizeof(v));
        return v;
    }
    explicit Native(U n,Point p) : points(n,point_vector::Copy(Value(p))) {}
    U Size() const { return U(points.size()); }
    void Set(U i,Point p) { points[i]=Value(p); }
    void Shrink(U n) { point_vector::Resize(points,n); }
    void Insert(U i,U count,Point p,bool alias) {
        const auto value=Value(p);
        point_vector::Insert(points,i,count,alias?points.back():value);
    }
    void Resize(U n,Point p) { point_vector::Resize(points,n,Value(p)); }
    void Erase(U first,U last) { point_vector::Erase(points,first,last); }
    void Assign(Native& src) { point_vector::Assign(points,src.points); }
    void Dump() const {
        Show(Size());Show(U(points.capacity()));
        for (const auto& v:points) {
            Point p;
            std::memcpy(&p,&v,sizeof(p));
            Show(p.x);Show(p.y);
        }
    }
    static void Limits() {
        point_vector::Points v;
        try { point_vector::Insert(v,0,0x20000000,{}); }
        catch (const std::length_error& e) {
            Check(!std::strcmp(e.what(),"vector<T> too long") && v.empty());
            return;
        }
        Check(false);
    }
};
} // namespace pointvec
int main(int argc,char** argv) { return pointvec::Cases<pointvec::Native>(argc,argv); }
