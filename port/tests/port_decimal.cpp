#include "gpg/Decimal.h"
#include <cerrno>
static int& Error() { return errno; }
static double Parse(const char* text,char** end) { return end ? gpg::STR_Strtod(text,end) : gpg::STR_Atof(text); }
#include "decimal_script.inc"
int main(int argc,char** argv) { return Run(argc>1?std::atoi(argv[1]):20000); }
