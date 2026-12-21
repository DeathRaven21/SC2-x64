#include "gpg/MD5.h"
#include <cstdio>
#include <memory>

struct Owned {
    unsigned& count;
    explicit Owned(unsigned& n) : count(n) {}
    virtual ~Owned() { ++count; }
};
static void Test(const void* bytes,unsigned size,unsigned word,bool present) {
    gpg::MD5Context context(bytes,size);
    gpg::MD5Digest digest;
    context.Final(digest.data());
    auto other=digest;
    if (word<4) ++other[word];
    unsigned deleted=0;
    {
        std::unique_ptr<Owned> owner;
        if (present) owner=std::make_unique<Owned>(deleted);
    }
    std::printf("%u %u %u %s\n",context.mCount,deleted,unsigned(digest!=other),
                gpg::MD5Context::Hex(digest.data()).c_str());
}

#include "md5wrap_script.inc"
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 4096); }
