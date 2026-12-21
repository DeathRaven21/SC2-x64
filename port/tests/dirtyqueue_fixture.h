#pragma once
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <io.h>

namespace dirtyqueue {
constexpr unsigned count=32;
struct Input {
    unsigned seed;
    unsigned Size() const { return seed%(count+1); }
    unsigned Index(unsigned i) const { return (seed*79+i*(2*(seed>>3)+1))&(count-1); }
};

template<class Runner> int Run(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    auto* f=std::tmpfile();
    if (!f) return 2;
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])):512;
    for (unsigned i=0;i<n;++i) {
        Input input{i};
        std::rewind(f);
        {
            Runner source;
            for (unsigned j=0;j<input.Size();++j) source.Attach(input.Index(j));
            source.Save(f);
        }
        long bytes=std::ftell(f);
        if (bytes<=0 || bytes>4096) std::abort();
        std::rewind(f);
        char data[4096];
        if (std::fread(data,1,bytes,f)!=size_t(bytes)) std::abort();
        std::fwrite(data,1,bytes,stdout);
        std::rewind(f);
        Runner target;
        // Leave one unrelated entry at the front. The rest are relinked
        // in archived order even if they had already been marked dirty.
        target.Attach(count);
        for (unsigned j=input.Size();j>0;--j) target.Attach(input.Index(j-1));
        target.Load(f);
        if (std::ftell(f)!=bytes) std::abort();
        target.CheckOrder(input);
    }
    std::fclose(f);
    return 0;
}
} // namespace dirtyqueue
