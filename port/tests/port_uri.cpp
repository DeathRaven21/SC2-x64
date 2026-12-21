#include "../src/moho/Uri.h"
#include <cstdio>
#include <cstdlib>

namespace {
bool Parse(const char* text,std::string* parts) {
    for (int i=0;i<5;++i) parts[i].assign(40,'P');
    return Moho::URI_Parse(text,parts[0],parts[1],parts[2],parts[3],parts[4]);
}
#include "uri_script.inc"
}

int main(int argc,char** argv) {
    RunURI(argc>1?std::atoi(argv[1]):880);
}
