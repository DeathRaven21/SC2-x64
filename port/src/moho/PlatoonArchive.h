#pragma once

namespace gpg { class ReadArchive; class WriteArchive; }

namespace Moho {
class CPlatoon;
void SQUAD_RegisterArchive();
void PLATOON_RegisterArchive();
void ReadSquads(gpg::ReadArchive&,CPlatoon&);
void WriteSquads(gpg::WriteArchive&,const CPlatoon&);
} // namespace Moho
