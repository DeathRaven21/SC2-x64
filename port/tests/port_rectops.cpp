#include "gpg/RectOps.h"
#include "float_fixture.h"
#include <utility>

namespace rectops {
using floats::Print;
using I=gpg::Rect2i;
using F=gpg::Rect2f;
template<class T,class V> void Ops(T a,const T& b,V factor) {
    Print(Width(a));Print(Height(a));
    T c=a;
    Print(c+=b);c=a;
    Print(c-=b);c=a;
    Print(c/=factor);c=a;
    Print(c*=factor);
}
static void Integer(I a,I b,int x,int y,int factor) {
    std::printf("%d%d%d ",Contains(a,x,y),Intersects(a,b),Touches(a,b));
    Ops(a,b,factor);
}
static void Float(F a,F b,float x,float y,float factor) {
    std::printf("%d%d%d%d ",Contains(a,x,y),Overlaps(a,b),Intersects(a,b),Touches(a,b));
    Ops(a,b,factor);
}
} // namespace rectops
#include "rectops_script.inc"
int main(int argc,char** argv) {
    for (int divisor:{0,-1}) {
        gpg::Rect2i invalid{INT_MIN,1,2,3};
        try { invalid/=divisor;return 1; } catch (const std::domain_error&) {}
    }
    return rectops::Run(argc>1?std::atoi(argv[1]):16384);
}
