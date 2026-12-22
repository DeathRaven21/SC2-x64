#include "templategen_native.h"

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return templategen::Run<templategen::Native>(argc>1?std::atoi(argv[1]):512);
}
