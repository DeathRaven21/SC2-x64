#include <string>

static void Dump(const std::string& text) {
    static const char hex[]="0123456789abcdef";
    for (unsigned char ch:text) { std::putchar(hex[ch>>4]); std::putchar(hex[ch&15]); }
    std::putchar(' ');
}
static int Run(U n) {
    floats::Random random{0xb6aa40};
    for (U i=0; i<n; ++i) {
        Record r{};
        r.Fill(random,i);
        constexpr U special[] = {
            0,0x80000000,0x7f800000,0xff800000,0x7fc01234,0x7f800123,
            0xffc00000,0xffc01234,0xff800123,1,0x80000001,0x007fffff,
            0x00800000,0x80000020,0x7f7fffff,0xff7fffff
        };
        if (i<sizeof(special)/sizeof(*special)) r.vFloat=floats::FromBits(special[i]);
        std::string label;
        if (i%8) label="line\n\t\"\\";
        label.append(r.data,r.used);
        std::string encoded=Write(r,label,i%5);
        Dump(encoded);
        Record q{};
        q.used=r.used;
        q.vFloat=33.75f;
        std::string decoded;
        int token=Read(encoded,q,decoded);
        std::vector<unsigned char> fields;
        q.Pack(fields);
        Dump(std::string(reinterpret_cast<const char*>(fields.data()),fields.size()));
        Dump(decoded);
        std::printf("%d\n",token);
    }
    // Deliberately feed non-round-tripping words, malformed numbers and
    // one/two-digit octal, unknown, and oversized string escapes.
    const char* words[] = {
        "1.#INF","-1.#INF","1.#QNAN","-1.#IND","nan","inf","-infinity","bad",
        "1e","1e+","1e-",".5","-.5","1.9x","1d3","0x100","123.456e-6","-0",
        "1e-60","1e40","-1e40","1e1000","1e-1000","1.40129846e-45"
    };
    for (auto* word:words) {
        Record q{};
        q.vFloat=33.75f;
        std::string label;
        int token=Read(std::string("1 -2 3 -4 5 -6 7 -8 9 -10 11 ")+word+
            " \"a\\1b\\23c\\4567d\\q\\777\\n\" * ",q,label);
        std::printf("%s %08x %d ",word,floats::Bits(q.vFloat),token);
        Dump(label);
        std::putchar('\n');
    }
    return 0;
}
