#include "../src/moho/ShadowFit.h"
using Moho::draw::Point2;
#include "shadowfit_fixture.h"

namespace fitcase {
namespace shadow=Moho::draw::shadow;
struct Native {
    void HullCase(const Points& p,Point2 a,Point2 b) {
        auto hull=shadow::Silhouette(p);
        Dump(hull.count);
        for (unsigned i=0;i<hull.count;++i) Dump(hull.points[i]);
        Dump(hull.Area());
        Dump(hull.Farthest(a,b));
    }
    Matrix3 Trap(Point2 a,Point2 b,Point2 c,Point2 d) {
        return shadow::Trapezoid(a,b,c,d);
    }
    Matrix3 Project(std::array<Point2,2> n,std::array<Point2,2> f,std::array<Point2,2> c,
                    const Points& p,float percent,float width,float offset) {
        return shadow::Fit{n[0],n[1],f[0],f[1],c[0],c[1],width,offset}.Project(p,percent);
    }
    Matrix4 Warp(const Matrix4& light,const Matrix4& full,const Matrix4& focus,
                 Vector3 eye,float z,int size,float percent) {
        return shadow::Warp(light,full,focus,eye,z,size,percent);
    }
};
}
int main(int argc,char** argv) {
    return fitcase::Exercise<fitcase::Native>(argc>1 ? std::atoi(argv[1]) : 128);
}
