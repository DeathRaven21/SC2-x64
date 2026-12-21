#pragma once
#include "saveheader_fixture.h"
#include "sessionser_fixture.h"
#include "gsmgame_fixture.h"
#include <array>

namespace savefile {
using anires::Check;
using anires::U;

inline bool Manager(U i) { return i%3!=1; }
inline U Index(U i) { return 0x810000ffu^saveheader::Seed(i); }
inline bool HasBlock(U i) { return i%17>6; }
inline bool Valid(U i) { return HasBlock(i) && i%17!=7; }
inline U FileVersion(U i) { return i%17==7 ? 21:22; }

inline void Prefix(FILE* f,U i) {
    std::array<unsigned char,0x2028> block{0x52,0x47,0x4d,0x48,1,0,0,0,0x28,0x20};
    constexpr unsigned char guid[]{0x3a,0xb4,0x42,0xfa,0x15,0x1f,0x70,0x4f,
                                    0xb0,0x8f,0x3e,0x7c,0x02,0x5b,0xbc,0x68};
    std::memcpy(block.data()+24,guid,16);
    switch (i%17) {
    case 0: return;
    case 1: Check(std::fwrite(block.data(),1,block.size()-1,f)==block.size()-1); return;
    case 2: block[i%4]^=0xff; break;
    case 3: block[i%4+4]^=0x80; break;
    case 4: case 5: case 6: block[24+i%16]^=0x01; break;
    case 8: case 9: for (U j=8;j<24;++j) block[j]=static_cast<unsigned char>(i*7+j);
        break;
    }
    Check(std::fwrite(block.data(),block.size(),1,f)==1);
}

template<class Driver> int Run(U n,const char* path) {
    Driver driver;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        auto f=std::fopen(path,"w+b");
        Check(f);
        Prefix(f,i);
        if (i%17>=2) driver.Write(f,i);
        Check(!std::fseek(f,0,SEEK_END));
        std::printf("%u %ld ",i,std::ftell(f));
        Check(!std::fseek(f,0x2028,SEEK_SET));
        for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::puts("");
        Check(!std::fclose(f));
        driver.Read(path,i);
        Check(!std::remove(path));
        if (i==0) driver.Read(path,i);
    }
    return 0;
}
} // namespace savefile
