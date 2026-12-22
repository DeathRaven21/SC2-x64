#include "gpg/Decimal.h"
#include <cerrno>
#include <cstdint>
#include <cstring>

namespace gpg {
namespace {

// 0xf1827f constructs a normalized 80-bit significand, then scales it by
// powers selected from successive octal digits of the decimal exponent.
// Keeping this precision avoids differences at binary64 halfway points.
struct Extended {
    std::uint16_t words[5]{}; // least significant word first
    int exponent=0;
};

// Nearest integers to 10^n * 2^(79 - floor(log2(10^n))).
constexpr Extended positive[]{
    {{0x0000,0x0000,0x0000,0x0000,0xa000},3}, // 10^1
    {{0x0000,0x0000,0x0000,0x0000,0xc800},6}, // 10^2
    {{0x0000,0x0000,0x0000,0x0000,0xfa00},9}, // 10^3
    {{0x0000,0x0000,0x0000,0x0000,0x9c40},13}, // 10^4
    {{0x0000,0x0000,0x0000,0x0000,0xc350},16}, // 10^5
    {{0x0000,0x0000,0x0000,0x0000,0xf424},19}, // 10^6
    {{0x0000,0x0000,0x0000,0x8000,0x9896},23}, // 10^7
    {{0x0000,0x0000,0x0000,0x2000,0xbebc},26}, // 10^8
    {{0x0000,0x0000,0x0400,0xc9bf,0x8e1b},53}, // 10^16
    {{0x0000,0xa100,0xcced,0x1bce,0xd3c2},79}, // 10^24
    {{0xf020,0xb59d,0x2b70,0xada8,0x9dc5},106}, // 10^32
    {{0x5dd0,0x25fd,0x1ae5,0x4f8e,0xeb19},132}, // 10^40
    {{0x9671,0x95d6,0x0e43,0x8d05,0xaf29},159}, // 10^48
    {{0xbff9,0x449f,0x81ed,0x8f12,0x8281},186}, // 10^56
    {{0x3cbf,0xa6d5,0xffcf,0x1f49,0xc278},212}, // 10^64
    {{0xc66f,0x8cdf,0x80e9,0x47c9,0x93ba},425}, // 10^128
    {{0x85bc,0x556a,0x3927,0xf78d,0xe070},637}, // 10^192
    {{0xddbc,0xde8d,0x9df9,0xebfb,0xaa7e},850}, // 10^256
    {{0xe6a1,0xe375,0xf2cc,0x2f29,0x8184},1063}, // 10^320
};
constexpr Extended negative[]{
    {{0xcccd,0xcccc,0xcccc,0xcccc,0xcccc},-4}, // 10^-1
    {{0x3d71,0xd70a,0x70a3,0x0a3d,0xa3d7},-7}, // 10^-2
    {{0x645a,0xdf3b,0x8d4f,0x6e97,0x8312},-10}, // 10^-3
    {{0xd3c3,0x652b,0xe219,0x1758,0xd1b7},-14}, // 10^-4
    {{0x0fd0,0x8423,0x1b47,0xac47,0xa7c5},-17}, // 10^-5
    {{0xa640,0x69b5,0xaf6c,0xbd05,0x8637},-20}, // 10^-6
    {{0x3d33,0x42bc,0xe57a,0x94d5,0xd6bf},-24}, // 10^-7
    {{0xfdc2,0xcefc,0x8461,0x7711,0xabcc},-27}, // 10^-8
    {{0x4c2f,0xe15b,0xc44d,0x94be,0xe695},-54}, // 10^-16
    {{0xc492,0x3b52,0x4475,0x14cd,0x9abe},-80}, // 10^-24
    {{0x67de,0x94ba,0x4539,0x1ead,0xcfb1},-107}, // 10^-32
    {{0x2324,0xe2c6,0xbabc,0x313b,0x8b61},-133}, // 10^-40
    {{0x5561,0xc159,0xb17e,0x7c53,0xbb12},-160}, // 10^-48
    {{0xeed7,0x8d2e,0xbe06,0x8592,0xfb15},-187}, // 10^-56
    {{0x3f24,0xe9a5,0xa539,0xea27,0xa87f},-213}, // 10^-64
    {{0xac7d,0xe4a0,0x64bc,0x467c,0xddd0},-426}, // 10^-128
    {{0x7b63,0xcc06,0x5423,0x8377,0x91ff},-638}, // 10^-192
    {{0xfa91,0x1939,0x637a,0x4325,0xc031},-851}, // 10^-256
    {{0x8921,0x38d0,0x4782,0xb897,0xfd00},-1064}, // 10^-320
};

template<unsigned N>
void ShiftLeft(std::uint16_t (&words)[N]) {
    unsigned carry=0;
    for (auto& word : words) {
        unsigned x=(unsigned(word)<<1)|carry;
        word=std::uint16_t(x);
        carry=x>>16;
    }
}

void Multiply(Extended& a,const Extended& b) { // 0xf18711
    // The original forms just the top six words. There is no contribution
    // from carries out of the omitted partial products.
    std::uint16_t high[6]{};
    for (unsigned i=0;i<5;++i) {
        for (unsigned j=i;j<5;++j) {
            std::uint32_t product=std::uint32_t(a.words[j])*b.words[4+i-j];
            std::uint32_t before=high[i]|(std::uint32_t(high[i+1])<<16);
            std::uint32_t sum=before+product;
            high[i]=std::uint16_t(sum);
            high[i+1]=std::uint16_t(sum>>16);
            if (sum<before && i<4) ++high[i+2];
        }
    }
    a.exponent+=b.exponent+1;
    while (!(high[5]&0x8000)) {
        ShiftLeft(high);
        --a.exponent;
    }
    if (high[0]>0x8000 || (high[0]==0x8000 && (high[1]&1))) {
        unsigned i=1;
        while (i<6 && !++high[i]) ++i;
        if (i==6) {
            high[5]=0x8000;
            ++a.exponent;
        }
    }
    for (unsigned i=0;i<5;++i) a.words[i]=high[i+1];
}

void Scale(Extended& result,int scale) {
    const auto* powers=scale<0 ? negative : positive;
    unsigned k=unsigned(scale<0 ? -scale : scale);
    for (unsigned base=0;k;k>>=3,base+=7)
        if (k&7) Multiply(result,powers[base+(k&7)-1]);
}

Extended Convert(const unsigned char* digits,unsigned count,int scale) { // 0xf3997c, 0xf18606
    Extended result{};
    for (unsigned i=0;i<count;++i) {
        unsigned carry=digits[i];
        for (auto& word : result.words) {
            auto x=word*10u+carry;
            word=std::uint16_t(x);
            carry=x>>16;
        }
    }
    result.exponent=79;
    while (!(result.words[4]&0x8000)) {
        ShiftLeft(result.words);
        --result.exponent;
    }
    if (scale) {
        result.words[0]=0;
        Scale(result,scale);
    }
    return result;
}

constexpr std::uint64_t infinity=0x7ff0000000000000ULL;
std::uint64_t Binary64(const Extended& value) { // 0xf38dbc
    if (value.exponent>1023) return infinity;
    if (value.exponent< -1076) return 0;
    std::uint64_t hi=0;
    for (unsigned i=4;i>0;--i) hi=(hi<<16)|value.words[i];
    // Exact ties truncate. Subnormals are rounded once before the final
    // bit is shifted out, as in the original double conversion.
    const unsigned shift=value.exponent< -1023 ? unsigned(-1023-value.exponent) : 0;
    const bool sticky=value.words[0] || (hi&((1ULL<<shift)-1));
    hi>>=shift;
    auto retained=hi>>11;
    if ((hi&0x400) && ((hi&0x3ff) || sticky)) ++retained;
    if (value.exponent< -1022) return retained>>1;
    return (std::uint64_t(value.exponent+1022)<<52)+retained;
}

bool Digit(char c) { return c>='0' && c<='9'; }

double Parse(const char* text,char** end,bool checkRange) {
    if (end) *end=const_cast<char*>(text);
    if (!text) { errno=EINVAL; return 0; }
    const char* p=text;
    while (*p==' ' || (*p>='\t' && *p<='\r')) ++p;
    bool sign=*p=='-';
    if (sign || *p=='+') ++p;
    unsigned char digits[25]{};
    unsigned count=0;
    std::int64_t scale=0;
    bool any=false;
    while (Digit(*p)) {
        unsigned char x=*p++-'0';
        any=true;
        if (count==25) ++scale;
        else if (count || x) digits[count++]=x;
    }
    if (*p=='.') {
        ++p;
        while (Digit(*p)) {
            unsigned char x=*p++-'0';
            any=true;
            if (count<25) {
                --scale;
                if (count || x) digits[count++]=x;
            }
        }
    }
    if (!any) return 0;
    if (*p=='e' || *p=='E' || *p=='d' || *p=='D') {
        const auto* marker=p++;
        const bool minus=*p=='-';
        if (minus || *p=='+') ++p;
        if (!Digit(*p)) p=marker;
        else {
            int magnitude=0;
            while (Digit(*p)) {
                if (magnitude<5201) magnitude=magnitude*10+(*p-'0');
                ++p;
            }
            if (magnitude>5201) magnitude=5201;
            scale+=minus ? -magnitude : magnitude;
        }
    }
    if (end) *end=const_cast<char*>(p);
    std::uint64_t bits=0;
    if (count) {
        // At 25 digits the scanner tests and increments the 24th digit.
        if (count==25) {
            --count;
            ++scale;
            if (digits[23]>=5) ++digits[23];
        }
        while (!digits[count-1]) { --count; ++scale; }
        if (scale>308) bits=infinity;
        else if (scale>=-348) bits=Binary64(Convert(digits,count,int(scale)));
        if (checkRange && (bits==0 || bits==infinity)) {
            errno=ERANGE;
            if (!bits) sign=false;
        }
    }
    if (sign) bits|=1ULL<<63;
    double result;
    std::memcpy(&result,&bits,sizeof(result));
    return result;
}

} // namespace

int STR_FloatDigits(float value,char (&digits)[18]) {
    std::uint32_t bits;
    std::memcpy(&bits,&value,sizeof bits);
    unsigned mantissa=bits&0x7fffffu;
    int exponent=int(bits>>23)&255;
    if (!exponent && !mantissa) {
        std::memset(digits,'0',sizeof digits);
        return 0;
    }
    if (exponent) mantissa|=0x800000;
    else {
        exponent=1;
        while (mantissa<0x800000u) { mantissa<<=1;--exponent; }
    }
    Extended x{};
    x.words[4]=std::uint16_t(mantissa>>8);
    x.words[3]=std::uint16_t(mantissa<<8);
    x.exponent=exponent-127;

    // The decimal estimate uses the biased exponent and the top eight
    // significand bits. The extra scale step multiplies by a truncated
    // tenth, different from the rounded entry in the powers table.
    const int biased=x.exponent+0x3fff;
    const int correction=(biased>>8)+2*int(mantissa>>16);
    int point=(biased*0x4d10+correction*0x4d-0x134312f4)>>16;
    Scale(x,-point);
    if (x.exponent>=0) {
        constexpr Extended tenth{{0xcccc,0xcccc,0xcccc,0xcccc,0xcccc},-4};
        Multiply(x,tenth);
        ++point;
    }

    // Put the binary point eight bits from the top of a 96-bit fraction.
    // Extract one digit per step by multiplying the remainder by ten.
    std::uint16_t fraction[6]{};
    std::memcpy(fraction,x.words,sizeof x.words);
    for (int shift=9+x.exponent;shift>0;--shift) ShiftLeft(fraction);
    for (char& digit:digits) {
        unsigned carry=0;
        for (auto& part:fraction) {
            unsigned product=part*10u+carry;
            part=std::uint16_t(product);
            carry=product>>16;
        }
        digit=char('0'+(fraction[5]>>8));
        fraction[5]&=255;
    }
    return point-1;
}

double STR_Strtod(const char* text,char** end) { return Parse(text,end,true); } // 0xf0dac6
double STR_Atof(const char* text) { return Parse(text,nullptr,false); } // 0xeff46c

} // namespace gpg
