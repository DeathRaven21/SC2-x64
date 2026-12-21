#pragma once
#include <memory>
#include <vector>

namespace gpg { class ReadArchive; class WriteArchive; }
namespace Moho {
class Sim;
class CArmyImpl;

// Sim keeps the ordered slots, including null entries. The session owns
// concrete armies once their first owning pointer has been read.
void WriteSimArmies(gpg::WriteArchive&,const Sim&);                            // 0x877a00
void ReadSimArmies(gpg::ReadArchive&,Sim&,std::vector<std::unique_ptr<CArmyImpl>>&); // 0x877a90
} // namespace Moho
