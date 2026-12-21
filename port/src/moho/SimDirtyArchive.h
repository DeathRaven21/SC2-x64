#pragma once

namespace gpg { class ReadArchive; class WriteArchive; }
namespace Moho {
class Sim;
void WriteDirtyEntities(gpg::WriteArchive&,const Sim&);                        // 0x877e90
void ReadDirtyEntities(gpg::ReadArchive&,Sim&);                                // 0x877f20
} // namespace Moho
