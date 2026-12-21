#include "../src/moho/MatrixOps.h"

namespace matrixops { using Moho::draw::Pose; }
#include "matrixops_fixture.h"

namespace matrixops {
using namespace Moho;
using namespace Moho::draw;
void Test(const Input& t) {
    Print(Multiply(t.a,t.b));
    auto m=t.mode==1 ? t.a : t.b;
    if (t.mode==1) MultiplyAffine(m,m,t.b);
    else if (t.mode==2) MultiplyAffine(m,t.a,m);
    else MultiplyAffine(m,t.a,t.b);
    Print(m);
    m=t.a;
    if (!Invert(m)) std::abort();
    Print(m);
    Print(RotationMatrix(t.axis,t.fov));
    Print(RotationMatrix(t.parent.rotation));
    Print(float(Tangent(t.fov)));
    Print(float(Cotangent(t.fov)));
    Print(PerspectiveFov(t.fov,t.aspect,t.nearZ,t.farZ));
    auto& v=t.b.row[1];
    Print(PerspectiveOffCenter(v[0],v[1],v[2],v[3],t.nearZ,t.farZ));
    V4 rows[4];
    std::memcpy(rows,&t.a,sizeof rows);
    rows[0].x=floats::FromBits(0x7f800021);
    Print(FromRows(rows[0],rows[1],rows[2],rows[3]));
    Print(Swizzle(rows[2],t.lane[0],t.lane[1],t.lane[2],t.lane[3]));
    Print(Lane(rows[2],t.lane[0]));
    Print(unsigned(Equal(t.parent,t.child)));
    Print(Compose(t.parent,t.child));
    const auto& p=t.parent;
    VAxes3 axes=p.ToMatrix().Upper3();
    std::printf("%s %s %s %s %s %s",Format(p.position).c_str(),Format(rows[1]).c_str(),
        Format(p.rotation).c_str(),Format(VEulers3{p.position.x,p.position.y,p.position.z}).c_str(),
        Format(axes).c_str(),Format(p).c_str());
}
} // namespace matrixops

int main(int argc,char** argv) {
    gpg::Matrix4 singular{};
    if (Moho::draw::Invert(singular)) return 2;
    for (auto& row:singular.row) for (float v:row) if (v!=0) return 3;
    return matrixops::Run(argc>1 ? std::atoi(argv[1]) : 2048);
}
