#include "AudioFiles.h"
#include "gpg/Str.h"
#include <cstdlib>

namespace Moho::audio {

FileResult Files::Open(const char* path,uint32_t& size,gpg::Stream*& handle,void*& data) const {
    DiskFileInfo details{};
    if (!info(path,&details,false,true)) return NotFound;
    auto stream=open(path);
    if (!stream) return NotFound;
    size=details.size;
    handle=stream.release();
    data=nullptr;
    return Ok;
}

FileResult Files::Close(gpg::Stream* stream) {
    delete stream;
    return Ok;
}

FileResult Files::Read(gpg::Stream* stream,void* dest,uint32_t bytes,uint32_t& read) {
    read=stream->ReadBlock(static_cast<char*>(dest),bytes);
    return read==bytes ? Ok : EndOfFile;
}

FileResult Files::Seek(gpg::Stream* stream,uint32_t position) {
    auto result=stream->VirtSeek(gpg::Stream::ModeReceive,gpg::Stream::OriginBegin,position);
    return result==position ? Ok : CouldNotSeek;
}

void* Memory::Allocate(uint32_t size) { return std::malloc(size); }
void* Memory::Resize(void* ptr,uint32_t size) { return std::realloc(ptr,size); }
void Memory::Release(void* ptr) { std::free(ptr); }

void Memory::Report(const char* label,const MemoryUsage& usage,
                    const std::function<void(const char*)>& log) {
    log(gpg::STR_Printf("* Walloc report : %s",label).c_str());
    log(gpg::STR_Printf("* Walloc memory status, committed memory:  %d bytes",usage.committed).c_str());
    log(gpg::STR_Printf("* Walloc memory status, total memory:  %d bytes",usage.total).c_str());
    log(gpg::STR_Printf("* Walloc memory status, free in small blocks memory:  %d bytes",usage.smallFree).c_str());
    log(gpg::STR_Printf("* Walloc memory status, in use memory:  %d bytes",usage.inUse).c_str());
    log("*");
    log("*");
}

} // namespace Moho::audio
