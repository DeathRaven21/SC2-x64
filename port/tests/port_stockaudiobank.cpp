// Small native probe for check_stockaudiobank.py. PCM goes only to stdout.
#include "../src/moho/AudioBank.h"
#include <array>
#include <cstdio>
#include <fcntl.h>
#include <io.h>
#include <vector>

int main(int argc,char** argv) {
    using Moho::audio::AudioBank;
    if (argc<2 || _setmode(_fileno(stdout),_O_BINARY)==-1) return 1;
    AudioBank bank;
    if (bank.Read(0,0,0,nullptr) || !bank.Open(argv[1])) return 2;
    for (int i=2;i<argc;++i) {
        if (bank.Open(argv[i])) {
            std::fprintf(stderr,"Accepted invalid directory %s\n",argv[i]);
            return 3;
        }
    }
    const auto& waves=bank.Samples();
    if (waves.empty() || bank.Read(waves.size(),0,0,nullptr)) return 4;
    for (size_t i=0;i<waves.size();++i) {
        const auto& s=waves[i];
        std::array<int16_t,4> guard={12,23,34,45},saved=guard;
        if (!bank.Read(i,s.frames,0,nullptr) || bank.Read(i,s.frames,1,guard.data()) ||
            bank.Read(i,s.frames-1,2,guard.data()) || bank.Read(i,0,1,nullptr) ||
            bank.Read(i,UINT32_MAX,1,guard.data()) || bank.Read(i,1,UINT32_MAX,guard.data()) ||
            guard!=saved) return 5;
        for (unsigned char c:s.name) std::printf("%02x",unsigned(c));
        std::printf(" %u %u %u %u %u %u %u %d %u %u %llu\n",
                    s.frames,s.storedBytes,s.loopFirst,s.loopLast,s.mode,s.rate,
                    unsigned(s.volume),int(s.pan),unsigned(s.priority),unsigned(s.channels),
                    static_cast<unsigned long long>(s.offset));
    }
    std::vector<int16_t> buf;
    unsigned wave,first,count;
    while (std::scanf("%u %u %u",&wave,&first,&count)==3) {
        if (wave>=waves.size() || !count || count>65536) return 6;
        const size_t length=size_t(count)*waves[wave].channels;
        buf.assign(length+2,-15849);
        if (!bank.Read(wave,first,count,buf.data()+1) ||
            buf.front()!=-15849 || buf.back()!=-15849) return 7;
        if (std::fwrite(buf.data()+1,sizeof(int16_t),length,stdout)!=length) return 8;
    }
    return std::fflush(stdout)?9:0;
}
