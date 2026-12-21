#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace prefetchtest {
inline void Check(bool ok) { if (!ok) std::abort(); }

inline void Bytes(const std::string& text) {
    static constexpr char digits[]="0123456789abcdef";
    for (unsigned char c:text) {
        std::putchar(digits[c>>4]);
        std::putchar(digits[c&15]);
    }
    std::putchar('\n');
}

struct Wire {
    const char* path;
    FILE* file;
    explicit Wire(const char* name) : path(name),file(std::fopen(path,"w+b")) { Check(file!=nullptr); }
    Wire(const Wire&) = delete;
    ~Wire() {
        Check(std::fgetc(file)==EOF && !std::ferror(file));
        std::fclose(file);
        std::remove(path);
    }
    void Rewind() {
        Check(!std::fflush(file));
        std::rewind(file);
        std::string bytes;
        int c;
        while ((c=std::fgetc(file))!=EOF) bytes.push_back(char(c));
        Check(!std::ferror(file));
        Bytes(bytes);
        std::rewind(file);
    }
};
} // namespace prefetchtest
