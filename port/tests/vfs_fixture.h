#pragma once
#include "disk_fixture.h"
#include <direct.h>

namespace vfs_test {
using namespace disk_fixture;
static unsigned watches;
static void Watch(const char* path) {
    ++watches;
    std::printf("W[%s]",path);
}
static void Register(void* p,unsigned n) {
    Expect(n>0 && std::fwrite(&n,4,1,stdout)==1);
    Expect(std::fwrite(p,1,n,stdout)==n);
}
} // namespace vfs_test
