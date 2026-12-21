#pragma once
#include "Console.h"
#include "D3DResources.h"

namespace Moho {

class D3DTextureCommands {
public:
    using Open=std::unique_ptr<gpg::Stream> (*)(const char*);
    explicit D3DTextureCommands(Console&);
    D3DTextureCommands(Console&,ID3DDeviceResources&,Open open=nullptr);
private:
    using Lookup=std::function<ID3DDeviceResources*()>;
    D3DTextureCommands(Console&,const Lookup&,Open);
    CConFunc mMipSkip,mDump;
};

} // namespace Moho
