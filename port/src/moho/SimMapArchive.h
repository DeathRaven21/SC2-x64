#pragma once

namespace gpg { class ReadArchive; class WriteArchive; }
namespace Moho {
class STIMap;
struct SimControlState;

void WriteMapAreas(gpg::WriteArchive&,const STIMap&,const SimControlState&);    // 0x877720
void ReadMapAreas(gpg::ReadArchive&,STIMap&,SimControlState&);                 // 0x877870
} // namespace Moho
