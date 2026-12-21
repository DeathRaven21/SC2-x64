#include "FloatText.h"
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace gpg {

namespace {
// The original CRT produces 17 significant decimal digits and then rounds
// that intermediate again to the requested precision. Carry may advance
// the decimal point. The first discarded digit decides ties.
void Round(char* digits, int count, int& exponent) {
    if (digits[count] >= '5') {
        int i=count-1;
        while (i>=0 && digits[i]=='9') digits[i--]='0';
        if (i>=0) ++digits[i];
        else { digits[0]='1'; ++exponent; }
    }
}
}

FloatText::FloatText(float value, FloatFormat format) {
    char* p=data;
    if (std::signbit(value)) *p++='-';
    bool fixed=format==FloatFormat::Fixed6;
    if (!std::isfinite(value)) {
        std::uint32_t bits;
        std::memcpy(&bits,&value,sizeof bits);
        if (std::isinf(value)) std::strcpy(p,fixed ? "1.#INF00" : "1.#INF");
        else if (bits==0xffc00000u) std::strcpy(p,fixed ? "1.#IND00" : "1.#IND");
        else std::strcpy(p,fixed ? "1.#QNAN0" : "1.#QNAN");
        return;
    }

    // Even the smallest binary32 value (2^-149) needs at most 112
    // significant digits. Get the exact expansion independently of the
    // process locale and floating point rounding mode.
    char sci[128];
    auto converted=std::to_chars(sci,sci+sizeof sci,std::fabs(value),std::chars_format::scientific,111);
    const char* suffix=sci+113;
    int exponent=0;
    for (const char* s=suffix+2;s<converted.ptr;++s) exponent=exponent*10+(*s-'0');
    if (suffix[1]=='-') exponent=-exponent;

    char digits[18];
    digits[0]=sci[0];
    std::memcpy(digits+1,sci+2,17);
    Round(digits,17,exponent);
    int precision=fixed ? exponent+7 : (format==FloatFormat::General6 ? 6 : 14);
    if (precision>=0 && precision<17) Round(digits,precision,exponent);
    if (precision>17) precision=17;
    if (precision==0 && exponent==-6) precision=1;
    auto digit=[&](int i) { return i>=0 && i<precision ? digits[i] : '0'; };
    int last=precision-1;
    if (!fixed) while (last>0 && digits[last]=='0') --last;
    if (!fixed && (exponent<-4 || exponent>=precision)) {
        *p++=digits[0];
        if (last) *p++='.';
        for (int i=1;i<=last;++i) *p++=digits[i];
        *p++='e';
        *p++=exponent<0 ? '-' : '+';
        int e=exponent<0 ? -exponent : exponent;
        *p++='0';
        *p++=char('0'+e/10);
        *p++=char('0'+e%10);
    } else {
        if (exponent<0) *p++='0';
        for (int i=0;i<=exponent;++i) *p++=digit(i);
        int decimals=fixed ? 6 : last-exponent;
        if (decimals>0) *p++='.';
        for (int i=1;i<=decimals;++i) *p++=digit(exponent+i);
    }
    *p=0;
}

} // namespace gpg
