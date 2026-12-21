#pragma once
#include <map>
#include <memory>
#include <string>

namespace gpg {
class ReadArchive;
class WriteArchive;
struct RRef;
}

namespace Moho {

using STIStringMap=std::map<std::string,std::string>;
using STISharedStrings=std::shared_ptr<STIStringMap>;

void STI_RegisterStringMap();
void STI_EnableStringMapLifetime();                                          // 0x60a920, called by 0x609870
gpg::ReadArchive& ReadSTIStrings(gpg::ReadArchive&,STISharedStrings&,gpg::RRef* owner); // 0x611250
gpg::WriteArchive& WriteSTIStrings(gpg::WriteArchive&,const STISharedStrings&,gpg::RRef* owner); // 0x6113d0

} // namespace Moho
