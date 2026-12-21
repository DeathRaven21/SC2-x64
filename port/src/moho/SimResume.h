#pragma once

namespace gpg { class ReadArchive; class WriteArchive; }
namespace Moho {
class Sim;
class SimBoot;

// Record-level game save and load. Call SIM_RegisterArchive() and
// gpg::SER_RunHelpers() before opening the archive.
// An ended operation leaves the writer untouched and returns false.
// Loading requires a boot prepared with the launch map and an empty session.
// It completes the session, replays sensors and invokes the scenario hooks.
bool SIM_SaveGameRecord(gpg::WriteArchive&,Sim&);                               // 0x87e820
void SIM_LoadGameRecord(gpg::ReadArchive&,SimBoot&);                           // 0x876d10
} // namespace Moho
