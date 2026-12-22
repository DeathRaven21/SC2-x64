#pragma once
#include "CommandGraphDraw.h"
#include <functional>

namespace Moho {
class BatchTextureCache;
struct ID3DDeviceResources;

struct CommandTextures {
    std::function<std::shared_ptr<ID3DTextureSheet>(const char*)> line;
    std::function<std::shared_ptr<CD3DBatchTexture>(const char*)> icon;
    static CommandTextures From(ID3DDeviceResources&,BatchTextureCache&);
};
void ReadCommandStyles(CommandStyles&,lua_State*,const CommandTextures&);        // 0xa242e0
} // namespace Moho
