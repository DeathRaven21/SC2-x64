#include "targets9_fixture.h"

static void Apply(const TargetCase& c) {
    auto color=CreateRenderTarget9(&device,c.color);
    auto cubeTarget=CreateCubeRenderTarget9(&device,c.cube);
    auto depth=CreateDepthStencilTarget9(&device,c.depth);
    RenderTargetD3D9 back(&device,surfaces);
    Context(back.GetContext());
    Context(color->GetContext());
    Context(cubeTarget->GetContext());
    Context(depth->GetContext());
    Check(!color->QueryFlag() && !depth->QueryFlag() && cubeTarget->Native()==&cube);
    std::printf("R%d,%d,%d,%d ",SurfaceId(color->Surface()),TextureId(color->Native()),
                SurfaceId(depth->Surface()),TextureId(depth->Native()));
    for (unsigned i=0;i<6;++i) std::printf("%d",SurfaceId(cubeTarget->Face(i)));
    color->Bind(c.stage); depth->Bind(c.stage+1);
    std::printf("h%d",SurfaceId(static_cast<IDirect3DSurface9*>(color->GetDC())));
    DrawCommands9 commands(&device);
    commands.Bind(ResolveSurfaces9(OutputContext(color,color,depth,0,0)));
    commands.Bind(ResolveSurfaces9(OutputContext(cubeTarget,c.face,depth,0,0)));
    commands.Bind(ResolveSurfaces9({}));
    if (c.reset) {
        color->Reset(); cubeTarget->Reset(); depth->Reset();
        Context(color->GetContext()); Context(cubeTarget->GetContext()); Context(depth->GetContext());
        Check(!color->GetDC() && !cubeTarget->Native());
        color->Bind(c.stage); depth->Bind(c.stage+1);
    }
    depth.reset(); cubeTarget.reset(); color.reset();
}

int main(int argc,char** argv) {
    Setup();
    return Run(argc>1 ? std::atoi(argv[1]) : 5000,Apply);
}
