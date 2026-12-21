#pragma once
namespace gpg { class WriteArchive; }

namespace Moho {
class Sim;

// The launch map and Lua environment are supplied by the host. For a
// reflected load, InitializeMap and PrepareRestore must precede the read.
// FinishRestore is called once the complete stream has been consumed.
void SIM_RegisterArchive();
void WriteSimFields(gpg::WriteArchive&,Sim&,int version);                      // 0x88b650
} // namespace Moho
