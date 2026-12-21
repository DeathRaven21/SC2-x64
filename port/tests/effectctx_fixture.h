#pragma once
#include "float_fixture.h"

namespace effectctx {

struct Sample {
    char name[62]{}, path[62]{}, data[45]{};
    unsigned flag, count, length;
    bool pool;
    struct Pair { char key[34]{}, value[34]{}; };
    Pair defs[24]{};

    static void Fill(char* s, unsigned n, floats::Random& r) {
        for (unsigned i = 0; i < n; ++i) s[i] = char(33+r.Next()%94);
    }

    Sample(unsigned i, floats::Random& r)
        : flag(r.Next()&255), count(i%25), length(i%4 ? 3+r.Next()%43 : 0), pool((i&2)!=0) {
        Fill(name,i%62,r);
        Fill(path,(i/3)%62,r);
        for (char& b : data) b = char(r.Next());
        for (unsigned k = 0; k < count; ++k) {
            Fill(defs[k].key, (i+k)%34,r);
            Fill(defs[k].value, r.Next()%34,r);
        }
    }
};

inline void Pair(const char* key, const char* value) {
    std::printf(" %s=%s",key,value);
}

inline void Context(unsigned source, unsigned flag, const char* label, const char* path,
                    const char* block, const char* first, const char* last,
                    long owners, bool pool, unsigned count) {
    std::printf("%u %u %s %s %ld %d %u ",source,flag,label,path,owners,pool,count);
    if (block) {
        std::printf("%d+%d ",int(first-block),int(last-first));
        for (auto p = first; p != last; ++p) std::printf("%02x",unsigned(uint8_t(*p)));
    }
}

} // namespace effectctx
