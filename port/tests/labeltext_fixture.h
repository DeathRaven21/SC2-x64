#pragma once
#include "float_fixture.h"
#include <string>

namespace labeltext {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr auto localization="function LOC(s) return 'long label ['..s..']' end";
inline U count;
inline void Text(const std::string& value) {
    std::printf(" %u:",unsigned(value.size()));
    for (unsigned char c:value) std::printf("%02x",c);
}
inline float Measure(const char* value) {
    Check(++count<2000);
    Text(value);
    float n=0;
    for (auto* p=reinterpret_cast<const unsigned char*>(value);*p;++p) {
        if (*p=='\n' || *p=='\r' || (*p&0xc0)==0x80) continue;
        n+=*p==' '?1.25f:*p=='\t'?3.5f:2.125f+float(*p%8)*.5f;
    }
    return n;
}
struct Case {
    U i;
    int Width() const { return 6+int(i*19%143); }
    int Horizontal() const { return int(i/3%4); }
    int Vertical() const { return int(i/7%4); }
    U Color() const { return 152721143u*(17+i); }
    bool Localize() const { return i&1; }
    bool Truncate() const { return i&2; }
    bool Wrap() const { return i&4; }
    bool Whitespace() const { return i&8; }
    bool Scrolling() const { return i&16; }
    float Delta() const { return float(int(i%83)-9)*.03125f; }
    std::string Input() const {
        const char* samples[]={"","a","abc","abcd","   ","withoutwhitespace",
            " \r\nA-B-C\r\n\t","\n\n\n","\r","\r\n","-a--x-","hello,  there!",
            " multi\tword with a very very long last token\n",
            u8"\u03b1\u03b2\u03b3-\u03b4",u8"\u65e5\u672c\u8a9e\u306e\u30c6\u30b9\u30c8",
            u8"abc\u200bdef",u8"\u200bA\u200b\u200b",u8"\n\u200b\r\n\u200b",
            u8"\u200b\u200babc\r\ndef\u200b",u8"\U0001f600--\u00e9\t\U0001f600",
            "a\tb\nc\rd\r\ne","-","- - -","a\n\n\rb","  \t",u8"\u200b"};
        if (i<sizeof(samples)/sizeof(*samples)*16) return samples[i/16];
        U seed=811+i;
        std::string out;
        for (unsigned j=0;j<i%24;++j) {
            seed=seed*1664525u+1013904223u;
            constexpr const char* parts[]={" ", "A","b","-","\r","\t","\n","\r\n","ab",
                "number123",u8"\u200b",u8"\u03a3",u8"\u4f8b",u8"\U0001f600"};
            out+=parts[seed%14];
        }
        return out;
    }
};

template<class Probe> int Run(int argc,char** argv) {
    const unsigned n=argc>1?unsigned(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        Case c{i};
        std::printf("%u",i);
        Probe p(c);
        count=0;
        p.Set(c.Input());
        p.Report();
        if (i%3==2) {
            count=0;
            p.Set(i&1?"Menu item":"");
            p.Report();
        }
        std::puts("");
    }
    return 0;
}
} // namespace labeltext