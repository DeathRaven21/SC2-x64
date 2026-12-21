#include "float_fixture.h"
#include <string>

namespace {
void Test(const char* text) {
    char* end=nullptr;
    Error()=17;
    double value=Parse(text,&end);
    const int strtodError=Error();
    Error()=17;
    double other=Parse(text,nullptr);
    const int atofError=Error();
    if (!end || end<text || end>text+std::strlen(text)) std::abort();
    floats::Print(value);
    floats::Print(other);
    std::printf("%u %d %d %s\n",unsigned(end-text),strtodError,atofError,text);
}

int Run(unsigned count) {
    const char* examples[]{"", " ", "  -", " //", " ++.1", ".","+.",".e1", ".0", "-.0", "-000", "+000.",
        "123", "-1e-10", "-1d-10", "1.2D+4", " 12.", "1.d;", "-0x71","0x1.5p17","08",".3.4",
        "1e", "1e+"," 4d-x", "1E+00E25", "1d2e3", "1.5.6"," --13.2","0e10000000","1e10000000",
        "-1e-1000000","NaN","-inf","1.#INF","-1.#QNAN","1e308", "-1.9e308", "1e-320",
        "1.7976931348623157e308","5e-324", "4.9406564584124654e-324", "1.25e-100", "1e-308",
        "9007199254740993","9007199254740995","12345678901234567890123456789","-0.1000000000000000000000000001"};
    for (auto* text:examples) Test(text);
    for (const char* text : {"\t.0","\v-0", "\f-1d2", "-0e-1000000", "-1.0e-900", "4e-324",
                             "2.2250738585072014e-308", "2.225073858507201e-308",
                             "1.7976931348623159e308","-3.4028234663852886e38",
                             "1234567890123456789012399.000", "9007199254740999.00000000000000000001",
                             "1.00000000000000011102230246251565404236316680908203125"}) Test(text);
    for (unsigned n : {24u,25u,26u,350u,5100u,5200u,5300u}) {
        Test(("-0."+std::string(n,'0')+"1e"+std::to_string(n+1)).c_str());
        Test(("3"+std::string(n,'0')+"e-"+std::to_string(n)).c_str());
    }
    floats::Random noise{0xeff46c};
    for (unsigned i=0;i<2048;++i) {
        constexpr char chars[]="   +-012345678900...eEdDxXnNaAIIfF";
        std::string s;
        for (unsigned k=noise.Next()%32;k;--k)
            s+=chars[noise.Next()%(sizeof(chars)-1)];
        Test(s.c_str());
    }
    floats::Random rng{0xf0dac6};
    for (unsigned i=0;i<count;++i) {
        const auto n=1u+rng.Next()%(i%7?14:42);
        const auto split=rng.Next()%(n+2);
        std::string s;
        if (i%4==0) s+="  ";
        if (i%3==0) s+="-";
        else if (i%5==0) s+="+";
        for (unsigned j=0;j<=n;++j) {
            if (j==split) s+='.';
            if (j<n) s+=char('0'+rng.Next()%10);
        }
        if (i%2) {
            s+="eEDd"[rng.Next()%4];
            s+=std::to_string(int(rng.Next()%701)-350);
        }
        if (i%5==0) s+="suffix";
        Test(s.c_str());
    }
    return 0;
}
} // namespace
