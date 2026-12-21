#include "orig32.h"
#include "../../include/gpg/Collision.h"
#include "../float_fixture.h"
using namespace gpg;
static bool Intersects(const OrientedBox& b, const Triangle& t, Vector3 normal) {
    return Call(0xb88320,{P(&b.axes),0,P(&t.c),0,P(&t.b),P(&t.a)},
                {P(&b.center),P(&b.extent),P(&normal)}) & 255;
}
#include "../boxtri_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? atoi(argv[1]) : 50000);
}
