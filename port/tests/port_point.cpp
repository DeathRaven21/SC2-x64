#include "gpg/Collision.h"
#include "float_fixture.h"
using namespace gpg;
using namespace gpg::collision;
static Matrix3 Product(const Matrix3& a, const Matrix3& b) { return a*b; }
#include "point_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? atoi(argv[1]) : 20000); }
