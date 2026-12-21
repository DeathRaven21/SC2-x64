#include "D3DTextureConsole.h"
#include "D3DDevice.h"
#include "gpg/FileStream.h"
#include <cstdlib>

namespace Moho {

// The global console outlives individual resource pools. Resolve the current
// pool on each execution, including after a device loss or reset.
D3DTextureCommands::D3DTextureCommands(Console& c)
    : D3DTextureCommands(c,[] { return CD3DDevice::Get().GetResources(); },nullptr) {}

D3DTextureCommands::D3DTextureCommands(Console& c,ID3DDeviceResources& resources,Open open)
    : D3DTextureCommands(c,[&resources] { return &resources; },open) {}

D3DTextureCommands::D3DTextureCommands(Console& c,const Lookup& lookup,Open open)
    : mMipSkip(c,"ren_MipSkipLevels","",[lookup](const ConsoleArgs& args) {       // 0x441d90
          if (args.size()!=2) return;
          if (auto* resources=lookup()) {
              int value=std::atoi(args[1].c_str());
              resources->SetSkipLevels(value<0 ? 0 : uint32_t(value));
          }
      }),
      mDump(c,"DumpPreloadedTextures","Dump debug texture info",                  // 0x441e20
            [lookup,open](const ConsoleArgs&) {
          auto* resources=lookup();
          if (!resources) return;
          constexpr auto path="PreloadedTextures.txt";
          auto stream=open ? open(path) : std::make_unique<gpg::FileStream>(path,gpg::Stream::ModeSend,0);
          if (!stream) return;
          resources->DumpPreloadedTextures(*stream);
          stream->VirtClose(gpg::Stream::ModeBoth);
      }) {}

} // namespace Moho
