#include "pipeline10_fixture.h"

static void Test(U slot) {
    PipelineStateD3D10 pipeline(&driver);
    pipeline.Defaults();
    pipeline.SetClipPlane(0,true,nullptr,nullptr,nullptr);
    pipeline.SetColorWrite(true,false);
    pipeline.SetFog(true,nullptr,0,0,0);
    pipeline.SetWireframe(true);
    pipeline.ClearTexture(slot);
    pipeline.Invalidate();
    pipeline.BeforeTechnique();
    pipeline.AfterTechnique();
    pipeline.ClearTextures();
}
#include "pipeline10_script.inc"

int main(int argc,char** argv) {
    return Run(argc>1 ? std::atoi(argv[1]) : 512);
}
