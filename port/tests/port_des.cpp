#include "gpg/DES.h"
using Decoder=gpg::DESImpl;
#include "des_script.inc"
int main(int argc,char** argv) {
    Decoder d;
    Decoder::Block bytes{};
    if (d.Decode(nullptr,8) || d.Decode(bytes.data(),0) || d.Decode(bytes.data(),8)) return 3;
    return Exercise(argc>1?std::atoi(argv[1]):2000);
}
