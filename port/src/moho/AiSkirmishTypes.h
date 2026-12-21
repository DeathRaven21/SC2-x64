#pragma once

namespace gpg { class ReadArchive; class WriteArchive; }
namespace Moho {
class Unit;

// The skirmish planner and the army own these objects. Register them in
// the surrounding archive before transferring a unit that refers to them.
void UNIT_RegisterAiLinks();
void UNIT_TransferAiLinks(gpg::ReadArchive&,Unit&);
void UNIT_TransferAiLinks(gpg::WriteArchive&,Unit&);
} // namespace Moho
