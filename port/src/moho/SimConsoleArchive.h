#pragma once

namespace gpg { class ReadArchive; class WriteArchive; }
namespace Moho {
class Sim;
void WriteSimConsole(gpg::WriteArchive&,const Sim&);                           // 0x877b30
void ReadSimConsole(gpg::ReadArchive&,Sim&);                                   // 0x877ca0
} // namespace Moho
