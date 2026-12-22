#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace uibrowser {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Print(const wchar_t* value) {
    std::printf("[");
    for (;*value;++value) std::printf("%04x",unsigned(*value));
    std::printf("]");
}
struct Trial {
    U i;
    const wchar_t* Protocol() const {
        const wchar_t* names[]{L"http",L"HTTPS",L"sc2-test",L"bad",L"",L"ok",L"X",L"sC2-Test",L"\u00e4",L"ht"};
        return names[i%10];
    }
    bool Invalid() const { return i%9==0; }
    std::vector<std::wstring> Configured() const {
        switch ((i/10)%6) {
        case 0: return {};
        case 1: return {L"http",L"https",L"HTTP",L"https"};
        case 2: return {L"HT",L"x",L"OK",L"sc2-test"};
        case 3: return {L"",L"sc2-TEST",L"\u00c4",L"HTTp"};
        case 4: return {L"bad",L"\u00e4",L"XX",L"https",L"\u00e4"};
        default: return {L"skirmish",L"a",L"dummy"};
        }
    }
    std::string Script() const {
        static const char* inputs[]{"'X'","'x:abcdefg'","'https://test.invalid/a%20b'",
                                    "'A\\000B'","'\\195\\169\\226\\130\\172'","12345","''",
                                    "'sc2-test:level?index='..i"};
        return "i="+std::to_string(i)+" assert(select('#',OpenURL("+inputs[(i/11)%8]+"))==0)";
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    Driver driver;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        driver.Run({i});
        std::printf("\n");
    }
    return 0;
}
} // namespace uibrowser
