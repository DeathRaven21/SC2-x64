#include "frame_fixture.h"

static void Apply(const Viewport& input, Viewport& a, Viewport& b, CursorContext::Point p, bool visible, U flags) {
    FrameCommands9 x(&d9,&query);
    FrameCommands10 y(&d10);
    x.BeginScene();
    y.BeginScene();
    x.SetViewport(input);
    y.SetViewport(input);
    x.GetViewport(a);
    y.GetViewport(b);
    x.SetCursor(p,&texture);
    x.ApplyCursor();
    x.ShowCursor(visible);
    x.EndScene();
    y.EndScene();
    x.Present(flags);
    y.Present(chains,flags);
}
#include "frame_script.inc"
int main(int argc, char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 100); }
