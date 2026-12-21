#include "DiskBdf.h"
#include "Disk.h"
#include <new>

namespace Moho {

// BdfIO's section methods dispatch to Alloc and Free just as at 0x46fcf0
// and 0x46fd00. Use matching array allocation and release for both.
void* BasicBDFLoadInterface::Alloc(size_t size) { return ::operator new[](size); } // 0x46fd10
void BasicBDFLoadInterface::Free(void* memory) { ::operator delete[](memory); }    // 0x46fd20

void* BasicBDFLoadInterface::Open(const char* name) {                           // 0x46fd30
    return DISK_Open(name).release();
}
void BasicBDFLoadInterface::Close(void* handle) {                               // 0x46fd70
    delete static_cast<gpg::Stream*>(handle);
}
bool BasicBDFLoadInterface::Read(void* handle, void* data, unsigned count) {     // 0x46fd90
    return static_cast<gpg::Stream*>(handle)->ReadBlock(static_cast<char*>(data),count)==count;
}

gpg::Bdf::Result DISK_LoadBdf(gpg::Bdf& file, const char* name) {
    int64_t ticks;
    unsigned bytes;
    return file.Load(name,ticks,bytes);
}
} // namespace Moho
