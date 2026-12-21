#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
using Bytes = std::vector<uint8_t>;
static const char toc[] = "../../../SC2 Game Copy/toc.win.bdf";

struct Memory : BaseIO {
    Bytes data;
    unsigned at = 0;
    int active = 0;
    bool fail = false;
    void* Alloc(size_t n) override { ++active; printf(" A"); return malloc(n ? n : 1); }
    void Free(void* p) override { --active; printf(" F"); free(p); }
    void* AllocSection(unsigned i, unsigned n) override {
        ++active;
        printf(" S%u,%u", i,n);
        return malloc(n ? n : 1);
    }
    void FreeSection(unsigned i, void* p) override { --active; printf(" D%u", i); free(p); }
    void* Open(const char*) override {
        printf(" O");
        if (fail) return nullptr;
        at = 0;
        ++active;
        return this;
    }
    void Close(void*) override { printf(" C"); --active; }
    bool Read(void*, void* p, unsigned n) override {
        printf(" R%u", n);
        if (n > data.size() - at) return false;
        memcpy(p, data.data() + at, n);
        at += n;
        return true;
    }
};

static uint32_t Get(const Bytes& b, unsigned pos) {
    uint32_t x;
    memcpy(&x,b.data() + pos,4);
    return x;
}
#include "stored_bdf.h"
static unsigned seed = 0xb7bf00;
static unsigned Pick(unsigned n) {
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return seed % n;
}

// Controlled, valid zlib streams with a stored block and a big-endian Adler-32.
static Bytes Generate(unsigned sections) {
    unsigned fixups = sections * 3;
    Bytes b(32 + (((fixups + sections) * 4 + 31) & ~31u));
    memcpy(b.data(), "MFDB", 4);
    Put(b,4,7);
    Put(b,24,fixups);
    Put(b,28,sections);
    Bytes raw;
    for (unsigned i = 0; i < sections; ++i) {
        unsigned start = unsigned(raw.size()), n = 24 + Pick(8056);
        Put(b,32 + (fixups + i) * 4, start);
        raw.resize(start+n);
        for (unsigned j = 0; j < n; ++j) raw[start+j] = uint8_t(Pick(256));
        for (unsigned k = 0; k < 3; ++k) {
            unsigned pos = start + 5*(2-k);
            Put(b,32 + (3*i+k)*4,pos);
            Put(raw,pos,k == 0 ? 0xffffffff : k == 1 ? 0 : Pick(n));
        }
    }
    AppendStoredBody(b,raw);
    return b;
}

static void Describe(const File& f, const File& owner, const Bytes& b, bool full) {
    unsigned n = Get(b,24), index = 0, base = 0;
    for (unsigned i = 0; i < f.Count(); ++i) {
        unsigned size = f.Size(i);
        if (size != owner.Size(i) || (&f != &owner && f.Data(i) == owner.Data(i))) abort();
        Bytes normalized(f.Data(i), f.Data(i) + size);
        while (index < n && Get(b,32+4*index) < base + size) {
            unsigned pos = Get(b,32+4*index++) - base;
            auto* p = f.Resolve(i,pos);
            if (p != owner.Resolve(i,pos)) abort();
            unsigned offset = p ? unsigned(uintptr_t(p) - uintptr_t(owner.Data(i))) : 0xffffffff;
            if (p && offset > size) abort();
            if (full) printf(" %u=%x", pos, offset);
            Put(normalized,pos,offset);
        }
        uint64_t hash = 14695981039346656037ull;
        for (uint8_t x : normalized) hash = (hash ^ x) * 1099511628211ull;
        printf(" section%u=%u,%016llx", i,size,(unsigned long long)hash);
        base += size;
    }
    if (index != n) abort();
}

#include <fcntl.h>
#include <io.h>
// Optional whole-corpus check. Frame the input so each runner can load its
// executable once. Describe writes a digest over data with addresses normalized.
static int CheckArchives() {
    _setmode(_fileno(stdin), _O_BINARY);
    Memory io;
    File file(io);
    unsigned size;
    while (fread(&size,4,1,stdin) == 1 && size) {
        io.data.resize(size);
        if (fread(io.data.data(),1,size,stdin) != size) return 8;
        int64_t t;
        unsigned n;
        unsigned code = file.Load("asset",t,n);
        if (code != 0 || file.Count() != Get(io.data,28)) {
            fprintf(stderr, "load error %u, %u sections\n", code, file.Count());
            return 10;
        }
        printf(" %u", n);
        Describe(file,file,io.data,false);
        file.Unload();
        if (io.active) return 11;
        puts(" OK");
        fflush(stdout);
    }
    return 0;
}

static int Run(int count) {
    for (int i = -1; i <= 15; ++i) printf("code%d %s\n", i, File::ErrorName(i));
    printf("probe %d %d\n", File::Probe(toc), File::Probe("none.missing"));
    Memory io;
    {
        File file(io);
        for (int i = -1; i < count; ++i) {
            unsigned code = 0;
            io.fail = false;
            if (i == -1) {
                auto* f = fopen(toc, "rb");
                if (!f) return 4;
                fseek(f,0,SEEK_END);
                io.data.resize(ftell(f));
                rewind(f);
                bool ok = fread(io.data.data(),1,io.data.size(),f) == io.data.size();
                fclose(f);
                if (!ok) return 5;
            } else {
                io.data = Generate(1 + Pick(7));
                auto& b = io.data;
                switch (i % 20) {
                case 0: io.fail = true; code = 11; break;
                case 1: b.resize(14); code = 12; break;
                case 2: memcpy(b.data(),"BDFM",4); code = 4; break;
                case 3: b[1] = 'A'; code = 3; break;
                case 4: Put(b,4,8); code = 2; break;
                case 5: b = Generate(0); break;
                case 6: b.resize(39); code = 12; break;
                case 7: b.resize(b.size()-5); code = 8; break;
                case 8: b.back() ^= 1; code = 10; break;
                case 9: Put(b,20,Get(b,20)+1); code = 7; break;
                case 10: Put(b,16,3); code = 7; break;
                }
            }
            int64_t ticks = -42;
            unsigned bytes = 17;
            printf("\nfile %d", i);
            unsigned result = file.Load("test",ticks,bytes);
            printf(" => %u %lld %u %u", result,(long long)ticks,bytes,file.Count());
            if (result != code) return 6;
            if (!result && file.Count()) {
                Describe(file,file,io.data,true);
                File copy(file);
                Describe(copy,file,io.data,false);
                copy.Unload();
            } else if (file.Count()) return 7;
            if (i % 13 == 0) file.Unload();
        }
    }
    printf("\nactive %d\n", io.active);
    return io.active != 0;
}
