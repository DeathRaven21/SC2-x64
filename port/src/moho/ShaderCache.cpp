#include "ShaderCache.h"
#include "Disk.h"
#include "Path.h"
#include "gpg/MD5.h"
#include <cstring>

namespace Moho {
ShaderCache::Digest ShaderCache::Hash(const gpg::MemBuffer<char>& bytes) {
    gpg::MD5Context context;
    context.Init();
    if (bytes.Size()) context.Update(bytes.mBegin,unsigned(bytes.Size()));
    uint32_t words[4];
    context.Final(words);
    std::array<uint8_t,16> digest;
    std::memcpy(digest.data(),words,sizeof words);
    return digest;
}

namespace {
constexpr uint32_t version=8;
bool ReadBytes(gpg::Stream& stream,void* out,uint32_t n) {
    return stream.ReadBlock(static_cast<char*>(out),n)==n;
}
} // namespace

void ShaderCache::LoadPresets(const std::string& path) {
    mPresets.Load(Device(),path.c_str());
}

void ShaderCache::Initialize(const char* path) {
    auto* fs=DISK_GetFileSystem();
    if (!fs || !path) return;
    mGlobalFile=fs->Resolve(path);
    LoadPresets(PATH_Directory(path,true)+"state_presets.lua");
    mGlobalDigest=Hash(DISK_CopyFile(mGlobalFile.c_str()));
    for (const auto& shader:fs->List("/effects","*.hlsl",false)) {
        auto hash=Hash(DISK_CopyFile(fs->Resolve(shader.c_str()).c_str()));
        mFiles.emplace(PATH_FileName(shader.c_str(),false),hash);
    }
}

bool ShaderCache::ValidCache(const std::string& path) {
    auto input=DISK_Open(path.c_str());
    uint32_t value;
    return input && input->ReadUInt32(value) && value==version;
}

void ShaderCache::Load() {
    auto* fs=DISK_GetFileSystem();
    if (!fs || mGlobalFile.empty()) return;
    auto dir=PATH_Directory(fs->ToVirtual(mGlobalFile.c_str()).c_str(),true);
    auto name=dir+"shader_cache.scr";
    DiskFileInfo info{};
    if (!fs->GetInfo(name.c_str(),&info)) return;
    auto path=fs->Resolve(name.c_str());
    if (!ValidCache(path)) return;
    auto input=DISK_Open(path.c_str());
    if (input) ReadCache(*input,info.size);
}

bool ShaderCache::ReadCache(gpg::Stream& input,uint32_t byteCount) {
    Digest shared{};
    uint32_t ver,n;
    if (!input.ReadUInt32(ver) || ver!=version || !ReadBytes(input,shared.data(),16) ||
        !input.ReadUInt32(n)) return false;
    // Even an entry with empty names occupies 35 bytes. Validate lengths
    // before reserving any storage or handing a size to D3DX.
    if (byteCount<24 || n>(byteCount-24)/35) return false;
    auto readCode=[&](Com<ID3DXBuffer>& buffer) {
        uint32_t size;
        if (!input.ReadUInt32(size) || size==0) return false;
        const auto pos=input.VirtTell(gpg::Stream::ModeReceive);
        if (pos<0 || uint64_t(pos)+size>byteCount) return false;
        ID3DXBuffer* raw=nullptr;
        if (FAILED(D3DXCreateBuffer(size,&raw)) || !raw) return false;
        buffer.reset(raw);
        return ReadBytes(input,raw->GetBufferPointer(),size);
    };
    mVariants.reserve(n);
    for (uint32_t i=0;i<n;++i) {
        Variant v;
        v.path=ReadShaderString(input);
        v.technique=ReadShaderString(input);
        uint8_t option;
        uint32_t count;
        if (!input.ReadUInt32(v.flags) || !input.ReadUInt8(option) ||
            !ReadBytes(input,v.digest.data(),16) || !input.ReadUInt32(count)) return false;
        const auto start=input.VirtTell(gpg::Stream::ModeReceive);
        if (start<0 || uint64_t(start)+2ull*count+8>byteCount) return false;
        v.option=option!=0;
        for (uint32_t j=0;j<count;++j) {
            if (input.VirtAtEnd()) return false;
            auto key=ReadShaderString(input);
            auto value=ReadShaderString(input);
            v.defines.emplace_back(std::move(key),std::move(value));
        }
        if (!readCode(v.vertexCode) || !readCode(v.pixelCode)) return false;
        auto found=mFiles.find(PATH_FileName(v.path.c_str(),false));
        if (found==mFiles.end()) continue;
        if (shared!=mGlobalDigest || v.digest!=found->second) {
            v.vertexCode.reset();
            v.pixelCode.reset();
            // The cache path appends the record even if recompilation failed.
            Compile(v,true);
        }
        mVariants.push_back(std::move(v));
    }
    return true;
}
} // namespace Moho
