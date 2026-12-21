#include "queues_fixture.h"

static void Apply(const U* actions,int n,int step) {
    DeviceResources9 resources;
    TextureContext c("queue");
    auto worker = [&] {
        for (int i=0;i<n;++i) {
            if (actions[i]==0) resources.Release(&indices[i]);
            else if (actions[i]==1) resources.Release(&vertices[i]);
            else resources.Release(&textures[i],c);
        }
        std::printf("w%u",U(resources.Test(&d)));
    };
    std::thread(worker).join();
    std::putchar('|');
    if (step==1) resources.DrainIndices();
    if (step==2) resources.DrainVertices();
    if (step==3) resources.DrainTextures();
    std::putchar('|');
    std::printf("m%u",U(resources.Test(&d)));
    std::printf("e%u,%u",U(resources.Test(&d)),U(TestDevice10()));
}
#include "queues_script.inc"
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 10); }
