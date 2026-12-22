#include "FloatText.h"
#include "gpg/LuaNumbers.h"
#include <algorithm>
#include "gpg/Decimal.h"
#include <cmath>
#include <cstdint>
#include <cstring>

namespace {
// The original CRT produces 17 significant decimal digits and then rounds
// that intermediate again to the requested precision. Carry may advance
// the decimal point. The first discarded digit decides ties.
void Round(char* digits,int count,int& exponent) {
    if (digits[count]>='5') {
        int i=count-1;
        while (i>=0 && digits[i]=='9') digits[i--]='0';
        if (i>=0) ++digits[i];
        else { digits[0]='1'; ++exponent; }
    }
}

int Digits(char (&digits)[18],float value) {
    if (!std::isfinite(value)) {
        // Old printf treated the marker as part of the digit string. Low
        // precision formats even round the marker, e.g. 1.$ for %.1f.
        std::uint32_t bits;
        std::memcpy(&bits,&value,sizeof bits);
        const char* marker=std::isinf(value)?"1#INF":bits==0xffc00000u?"1#IND":"1#QNAN";
        std::memset(digits,'0',sizeof digits);
        std::memcpy(digits,marker,std::strlen(marker));
        return 0;
    }
    int exponent=gpg::STR_FloatDigits(value,digits);
    Round(digits,17,exponent);
    return exponent;
}

// Emit an unsigned magnitude. Lua accepts at most two digits of precision,
// while archive conversions use 6 or 14. A float has at most 39 integer digits.
char* Magnitude(char* p,float value,char mode,int precision,bool alternate) {
    const bool fixed=mode=='f';
    const bool general=mode=='g'||mode=='G';
    if (general && !precision) precision=1;
    char digits[18];
    int exponent=Digits(digits,value);
    int keep=fixed ? exponent+precision+1 : general ? precision : precision+1;
    if (keep>=0 && keep<17) Round(digits,keep,exponent);
    if (keep==0 && exponent==-precision) keep=1;
    auto digit=[&](int i) { return i>=0 && i<keep && i<17 ? digits[i] : '0'; };
    const bool scientific=!fixed && (!general || exponent< -4 || exponent>=precision);
    int decimals=precision;
    if (general) {
        int last=precision-1;
        if (!alternate) while (last>0 && digit(last)=='0') --last;
        decimals=scientific?last:std::max(0,last-exponent);
        // The CRT uses decimal position zero for the special value zero.
        if (alternate && value==0) decimals=precision;
    }
    const int point=scientific?0:exponent;
    if (point<0) *p++='0';
    for (int i=0;i<=point;++i) *p++=digit(i);
    if (decimals>0 || alternate) *p++='.';
    for (int i=1;i<=decimals;++i) *p++=digit(point+i);
    if (scientific) {
        *p++=mode=='G'||mode=='E'?'E':'e';
        *p++=exponent<0?'-':'+';
        const int e=std::abs(exponent);
        *p++='0';
        *p++=char('0'+e/10);
        *p++=char('0'+e%10);
    }
    return p;
}
} // namespace

gpg::FloatText::FloatText(float value,FloatFormat format) {
    char* p=data;
    if (std::signbit(value)) *p++='-';
    *Magnitude(p,value,format==FloatFormat::Fixed6?'f':'g',
               format==FloatFormat::General14?14:6,false)=0;
}

extern "C" int sc2_lua_float_item(char* out,size_t capacity,const char* form,float value) {
    if (!form || *form++!='%') return 0;
    bool zero=false,left=false,space=false,plus=false,alternate=false;
    while (*form) {
        if (*form=='0') zero=true;
        else if (*form=='-') left=true;
        else if (*form==' ') space=true;
        else if (*form=='+') plus=true;
        else if (*form=='#') alternate=true;
        else break;
        ++form;
    }
    auto number=[&]() {
        int n=0;
        for (int i=0;i<2 && *form>='0' && *form<='9';++i) n=n*10+*form++-'0';
        return n;
    };
    const int width=number();
    int precision=6;
    if (*form=='.') { ++form;precision=number(); }
    if (!*form || !std::strchr("eEfgG",*form) || form[1]) return 0;
    char body[144];
    const int length=int(Magnitude(body,value,*form,precision,alternate)-body);
    const char sign=std::signbit(value)?'-':plus?'+':space?' ':0;
    const int size=length+(sign!=0);
    const int pad=std::max(0,width-size);
    if (!out || size_t(size+pad)>=capacity) return 0;
    auto fill=[&](char c) { std::memset(out,c,pad);out+=pad; };
    if (!left && !zero) fill(' ');
    if (sign) *out++=sign;
    if (!left && zero) fill('0');
    std::memcpy(out,body,length);
    out+=length;
    if (left) fill(' ');
    *out=0;
    return 1;
}
