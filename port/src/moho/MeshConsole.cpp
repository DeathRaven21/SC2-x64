#include "MeshConsole.h"
#include "MeshRenderer.h"
#include "gpg/MeshFormatter.h"

namespace Moho::draw {
void MeshConsole::Rebatch(const ConsoleArgs& args) {
    if (args.size()!=3) {
        ConsolePrint("usage: mesh_Rebatch [allowInstancing] [allowFloat16]");
        return;
    }
    // This command compares strings directly, unlike the boolean variables.
    gpg::gal::MeshFormatter::hardwareInstancing=args[1]=="true";
    gpg::gal::MeshFormatter::allowFloat16=args[2]=="true";
    MeshRenderer::Get().ReleaseStreams();
}
} // namespace Moho::draw
