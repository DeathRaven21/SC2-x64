#include "gpg/Collision.h"
#include "float_fixture.h"
using namespace gpg;
using namespace gpg::collision;
#include "oriented_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? atoi(argv[1]) : 30000); }
