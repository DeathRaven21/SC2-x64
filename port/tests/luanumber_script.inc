#include <string>

static void Parse(const std::string& word) {
    float x=0.0f;
    bool success=Read(word,x);
    std::printf(" %d %08x\n",int(success),success?floats::Bits(x):0);
}

static void Run(unsigned n) {
    static constexpr unsigned edges[]={
        0,0x80000000,1,0x80000001,0x007fffff,0x00800000,0x7f7fffff,0xff7fffff,
        0x7f800000,0xff800000,0x7fc01234,0xffc01234,0xffc00000,0x7f801234,
        0x3f800000,0x3dcccccd,0x80040533,0x3f800001,0x7f000000,0x00800001
    };
    floats::Random rng{0xecfa50};
    for (unsigned i=0;i<n;++i) {
        const unsigned bits=i<sizeof(edges)/sizeof(*edges) ? edges[i] : rng.Next();
        auto word=Write(floats::FromBits(bits));
        std::printf("%08x %s",bits,word.c_str());
        Parse(word);
    }
    unsigned idx=0;
    for (const char* text:{"","0"," ","+","-","1e","1e+"," 1 ","+1.5e+20","-.2D-5","0x10","-0xff",
            "0XFFFFFFFF","0x80000000","-0x80000001","0x100000000","0x1p4","0x1.1","0x",
            "0x1 ","+0xF","+0xE5","0x-4","nan","inf","-1.#INF","1e+500","-1e-500",
            "1.40129846e-45","0.100000005","999999.5","0x7fffffff","-0","0d0","1e1d1"}) {
        std::printf("parse%u",idx++);
        Parse(text);
    }
    std::printf("nul"); Parse(std::string("123\0",4));
    std::printf("nul2"); Parse(std::string("1\0.25",5));
}
