#pragma once
#include "NetStats.h"
#include "TextureVertex.h"
#include "gpg/Time.h"

namespace Moho {
class PrimBatcher;
class IClientManager;
namespace draw {
struct BandwidthGraph {
    struct Canvas {
        virtual ~Canvas()=default;
        virtual void Font(int height,const char* face)=0;
        virtual float Ascent() const=0;
        virtual float Descent() const=0;
        virtual float Width(const char*)=0;
        virtual void Text(const char*,TextureUV,unsigned color)=0;
        virtual void Solid(unsigned color)=0;
        virtual void Quad(const TextureVertex&,const TextureVertex&,const TextureVertex&,const TextureVertex&)=0;
        virtual void Line(const TextureVertex&,const TextureVertex&)=0;
    };
    gpg::time::Timer updated{gpg::time::GetTicks()};                           // 0x1088ba0
    int scale=1024;                                                           // 0x15268f0

    void Draw(Canvas&,IClientManager*,int x,int y,int width,int height);       // 0x9f6f00
    static void Plot(Canvas&,const std::vector<NetRate>&,int x,int bottom,
                     float scale,unsigned sent,unsigned received);             // 0x9f6d30
};
void DrawBandwidth(PrimBatcher&,IClientManager*,int x,int y,int width,int height);
} // namespace draw
} // namespace Moho
