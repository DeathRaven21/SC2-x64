#include "../src/moho/ShadowFit.h"
using Moho::draw::Point2;
#include "shadowlines_fixture.h"

namespace lines {
namespace shadow=Moho::draw::shadow;
struct Native {
    static void Print(const shadow::Hull& h) {
        Dump(h.count);
        for (U i=0;i<h.count;++i) Dump(h.points[i]);
    }
    static void Hull(const Points& p) {
        shadow::Hull c;
        Print(c);
        auto a=shadow::Silhouette(p);
        auto b=a;
        c=a;
        if (a.count) a.points[0].x+=1;
        const auto& same=b;
        b=same;
        Print(a); Print(b); Print(c);
    }
    static void Project(Point2 a,Point2 b,Point2 c,Point2 d) {
        Dump(shadow::TrapezoidMatrix(a,b,c,d));
    }
    static void Lines(Point2 a,Point2 b,Point2 c,Point2 d) {
        shadow::Line ab{a,b};
        auto side=ab.Perpendicular();
        Dump(ab); Dump(side); Dump(side.Through(c));
        Dump(double(ab.SignedDistance(c)));
        Point2 point{};
        Dump(U(ab.Crossing({c,d},point)));
        Dump(point);
        Dump(shadow::Orientation(a,b,c));
        Dump(U(shadow::Before(a,b)));
        Dump(shadow::Intersection(a,b,c,d));
    }
};
} // namespace lines
int main(int argc,char** argv) { return lines::Run<lines::Native>(argc,argv); }
