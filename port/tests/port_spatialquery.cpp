#include "spatialquery.h"
int main(int argc,char** argv) {
    return tree::Queries<tree::NativeQuery>(argc>1 ? std::atoi(argv[1]) : 4096);
}
