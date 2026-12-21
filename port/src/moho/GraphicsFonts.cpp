#include "GraphicsFonts.h"
#include "Path.h"
#include "ZipArchive.h"
#include "gpg/DES.h"
#include "gpg/Log.h"
#include "gpg/MemBufferStream.h"
#include <cstring>
#include <windows.h>

namespace Moho {
namespace {
void RegisterFont(void* bytes,unsigned length) {
    DWORD count = 0;
    ::AddFontMemResourceEx(bytes,length,nullptr,&count);
}

gpg::MemBuffer<char> DecodeFont(const gpg::MemBuffer<char>& file, const FontDecodeMaterial& material) {
    gpg::DESImpl decoder;
    std::memcpy(decoder.key1.data(),material.data()+13,8);
    std::memcpy(decoder.key2.data(),material.data()+23,8);
    decoder.passes = 1;
    decoder.padding = decoder.chaining = false;
    if (!decoder.Decode(reinterpret_cast<const uint8_t*>(file.mBegin),file.Size()) ||
        !decoder.Size() || decoder.Size()>UINT32_MAX) return {};
    auto decoded = gpg::CopyMemBuffer(decoder.Data(),unsigned(decoder.Size()));
    ZipArchive archive(std::make_shared<gpg::MemBufferStream>(decoded,unsigned(decoded.Size())));
    return archive.Copy(0);                                                       // 0x433970
}
} // namespace

void LoadGraphicsFonts(GraphicsFontFiles& files, const FontDecodeMaterial& material,
                       FontRegistrar addFont) {                                 // 0x433300
    if (!addFont) addFont = RegisterFont;
    for (const auto& name : files.List("/fonts","*.ttf*",true)) {
        gpg::LOG_Printf("adding font file %s",name.c_str());
        auto path = files.Resolve(name.c_str(),nullptr);
        if (path.empty()) continue;
        auto file = files.Read(path.c_str());
        if (!file.mBegin) continue;
        const char* ext = PATH_Extension(path.c_str());
        if (ext && !_stricmp(ext,"enc")) file = DecodeFont(file,material);
        if (file.mBegin && file.Size()<=UINT32_MAX) addFont(file.mBegin,unsigned(file.Size()));
    }
}

} // namespace Moho
