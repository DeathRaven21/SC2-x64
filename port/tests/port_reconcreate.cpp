#include "reconcreate_native.h"

int main(int argc,char** argv) {
    return reconcreate::Run<reconcreate::Native>(argc>1?std::atoi(argv[1]):256);
}
