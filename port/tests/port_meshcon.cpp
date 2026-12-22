#include "meshcon_fixture.h"
#include "MeshConsole.h"
#include "MeshRenderer.h"
#include "ThreadDispatch.h"
#include "gpg/MeshFormatter.h"

namespace meshcon {
using namespace Moho;
using namespace Moho::draw;
struct Native final : IConOutputHandler,MeshRenderer::Owner {
    Console& registry=Console::Get();
    unsigned releases=0;
    Native() {
        AddConsoleOutputHandler(*this);
        Attach(MeshRenderer::Get());
    }
    ~Native() override { RemoveConsoleOutputHandler(*this); }
    void ResetStreams(bool release) override { Check(release); ++releases; }
    void Output(const char* text) override { meshcon::Output(text); }
    void Describe(const char* key) {
        auto* cmd=registry.Find(key);
        Check(cmd);
        std::printf("%s %s\n",cmd->Name(),cmd->Help());
    }
    void Execute(const char* line) { registry.Execute(line); }
    static void Field(bool flag) { std::printf(" %x",unsigned(flag)); }
    template<class T> static void Field(T value) {
        U bits;
        static_assert(sizeof value==sizeof bits);
        std::memcpy(&bits,&value,sizeof bits);
        std::printf(" %x",bits);
    }
    void Report() {
        UserMeshOptions options;
        Check(options.forceLOD==MeshSettings::forceLOD && options.reduceLOD==MeshSettings::reduceLOD &&
              options.fadeDistance==MeshSettings::dissolve && options.minimumOpacity==MeshSettings::dissolveCutoff);
        Field(MeshSettings::skinned);
        Field(MeshSettings::staticMeshes);
        Field(MeshSettings::dissolve);
        Field(MeshSettings::dissolveCutoff);
        Field(MeshSettings::maxHires);
        Field(MeshSettings::maxLores);
        Field(MeshSettings::showMaterials);
        Field(MeshSettings::allowLoading);
        Field(MeshSettings::allowStreaming);
        Field(MeshSettings::lowMemoryLimit);
        Field(MeshSettings::lowMemoryPad);
        Field(MeshSettings::forceLOD);
        Field(MeshSettings::reduceLOD);
        Field(MeshSettings::showBoneWeights);
        Field(gpg::gal::MeshFormatter::hardwareInstancing);
        Field(gpg::gal::MeshFormatter::allowFloat16);
        std::printf(" %u\n",releases);
    }
};
} // namespace meshcon

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return meshcon::Run<meshcon::Native>(argc,argv);
}
