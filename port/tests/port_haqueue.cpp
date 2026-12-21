#include "gpg/HaStarQueue.h"
using Queue = gpg::HaStar::OpenQueue<int>;
#include "haqueue_script.inc"
int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 50000); }
