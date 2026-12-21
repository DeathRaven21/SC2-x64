#include "targets10_fixture.h"

static void Apply(const TargetCase& c) {
    Start(c);
    floats::Print(TargetFormat9(c.color.format)); floats::Print(DepthFormat9(c.depth.format));
    floats::Print(TargetFormat10(c.color.format)); floats::Print(RenderFormat10(backFormat));
    auto color=CreateRenderTarget10(&device,c.color);
    auto cube=CreateCubeRenderTarget10(c.cube);
    auto depth=CreateDepthStencilTarget10(&device,c.depth);
    RenderTargetD3D10 back(textures+2,colors+1,shaders+2);
    Context(back.GetContext()); Context(color->GetContext()); Context(cube->GetContext()); Context(depth->GetContext());
    Check(!color->QueryFlag() && !color->GetDC() && !depth->QueryFlag() && next==2);
    auto handles=[&] {
        Handles(color->Native(),color->Target(),color->View(),depth->Native(),depth->Target(),depth->View());
    };
    handles();
    color->Bind(c.stage); depth->Bind(c.stage+1);
    DrawCommands10 commands(&device);
    commands.Bind(ResolveViews10(OutputContext(color,color,depth,0,0)));
    commands.Bind(ResolveViews10(OutputContext(cube,c.face,depth,0,0)));
    commands.Bind(ResolveViews10({}));
    if (c.reset) {
        color->Reset(); depth->Reset();
        Context(color->GetContext()); Context(depth->GetContext());
        handles();
    }
    Check(!depthDrops);
    bool releaseView=depth->View()!=nullptr;
    depth.reset(); cube.reset(); color.reset();
    Check(depthDrops==U(releaseView));
}

int main(int argc,char** argv) {
    Setup();
    return Run(argc>1 ? std::atoi(argv[1]) : 5000,Apply);
}
