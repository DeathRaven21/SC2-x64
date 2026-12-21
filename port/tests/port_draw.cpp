#include "draw_fixture.h"

static std::optional<IDirect3DSurface9*> Surface(U id) {
    if (!id) return {};
    return Token<IDirect3DSurface9>(View(id));
}
static void Apply(const Case& c, DrawContext draw, DrawIndexedContext indexed, U topology10) {
    static DrawCommands9 a(&d9);
    static DrawCommands10 b(&d10);
    a.Bind({Surface(c.first),Surface(c.second),Surface(c.cube),Surface(c.depth)});
    Views10 views{Token<ID3D10RenderTargetView>(View(c.first)),Token<ID3D10DepthStencilView>(View(c.depth))};
    b.Bind(views);
    a.Clear(c.flags&1,c.flags&2,c.flags&4,c.argb,c.z,c.mask);
    b.Clear(views,c.flags&1,c.flags&2,c.flags&4,c.argb,c.z,c.mask);
    bool aOk = a.SetLayout(Token<IDirect3DVertexDeclaration9>(0x43));
    bool bOk = b.SetLayout(Token<ID3D10InputLayout>(0x43));
    std::printf("%d%d ",aOk,bOk);
    VertexBufferContext v(c.type,500,c.stride,1);
    IndexBufferContext ix(20);
    ix.format = c.format;
    a.SetVertexBuffer(c.stream,Token<IDirect3DVertexBuffer9>(0x44),v,c.frequency,c.start);
    b.SetVertexBuffer(c.stream,Token<ID3D10Buffer>(0x44),v,c.frequency,c.start);
    a.SetIndexBuffer(Token<IDirect3DIndexBuffer9>(0x45));
    b.SetIndexBuffer(Token<ID3D10Buffer>(0x45),ix);
    a.Draw(draw);
    a.DrawIndexed(indexed);
    draw.topology = indexed.topology = topology10;
    b.Draw(draw);
    b.DrawIndexed(indexed);
    a.UnsetVertexBuffer(c.stream);
    a.UnsetIndexBuffer();
}
#include "draw_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? std::atoi(argv[1]) : 16000); }
