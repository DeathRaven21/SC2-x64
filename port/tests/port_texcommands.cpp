#include "../src/moho/D3DTextureConsole.h"
#include "gpg/MemBufferStream.h"
#include <cstdio>
#include <cstdlib>

using namespace Moho;
static Console registry;
struct Resources final : ID3DDeviceResources {
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,Moho::ResourceWatcher*,bool) override { std::abort(); }
    void SetSkipLevels(uint32_t value) override { std::printf("skip%u ",value); }
    void DumpPreloadedTextures(gpg::Stream& out) override {
        if (!out.WriteBlock("contents",8)) std::abort();
    }
};
static std::unique_ptr<gpg::Stream> Capture(const char* path) {
    std::printf("file[%s] ",path);
    struct Sink final : gpg::MemBufferStream {
        Sink() : MemBufferStream(64) {}
        bool VirtClose(Mode mode) override {
            if (mode!=ModeBoth) std::abort();
            std::printf("write[%.*s] closed ",int(mWritePos-mWriteStart),mWriteStart);
            return true;
        }
    };
    return std::make_unique<Sink>();
}
static void Describe(const char* name) {
    auto* c=registry.Find(name);
    std::printf("%s [%s]\n",c->Name(),c->Help());
}
static void Run(const char* line) {
    registry.Execute(line);
    std::putchar('\n');
}
#include "texcommands_script.inc"
int main(int argc,char** argv) {
    if (!Console::Get().Find("ren_MipSkipLevels") || !Console::Get().Find("DumpPreloadedTextures")) return 3;
    Resources resources;
    int result;
    {
        D3DTextureCommands commands(registry,resources,Capture);
        result=Exercise(argc>1?std::atoi(argv[1]):1000);
    }
    if (registry.Find("ren_MipSkipLevels") || registry.Find("DumpPreloadedTextures")) return 4;
    return result;
}
