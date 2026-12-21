#pragma once
#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <io.h>
#include <string>
#include <vector>

namespace disk_fixture {
using U = uint32_t;
using Bytes = std::vector<char>;
static void Check(bool ok, int line) {
    if (!ok) {
        std::fprintf(stderr,"disk fixture failure at %d\n",line);
        std::abort();
    }
}
#define Expect(test) disk_fixture::Check(bool(test),__LINE__)
static void Add(Bytes& bytes, U value, int count = 4) {
    for (int i=0; i<count; ++i) {
        bytes.push_back(char(value));
        value >>= 8;
    }
}
static inline Bytes Archive(const std::string& name, const Bytes& bytes) {
    Bytes shared;
    Add(shared,20,2);
    Add(shared,0,12);
    Add(shared,U(bytes.size()));
    Add(shared,U(bytes.size()));
    Add(shared,U(name.size()),2);
    Add(shared,0,2);
    Bytes out;
    Add(out,0x04034b50);
    out.insert(out.end(),shared.begin(),shared.end());
    out.insert(out.end(),name.begin(),name.end());
    out.insert(out.end(),bytes.begin(),bytes.end());
    U offset = U(out.size());
    Add(out,0x02014b50);
    Add(out,20,2);
    out.insert(out.end(),shared.begin(),shared.end());
    Add(out,0,14);
    out.insert(out.end(),name.begin(),name.end());
    U directory = U(out.size()) - offset;
    Add(out,0x06054b50);
    Add(out,0);
    Add(out,1,2);
    Add(out,1,2);
    Add(out,directory);
    Add(out,offset);
    Add(out,0,2);
    return out;
}
static void Save(const char* name, const Bytes& bytes) {
    auto f = std::fopen(name,"wb");
    Expect(f && std::fwrite(bytes.data(),1,bytes.size(),f)==bytes.size());
    Expect(std::fclose(f)==0);
}
} // namespace disk_fixture
