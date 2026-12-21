#pragma once
#include <string>

namespace Moho {

// Retains the separators in each part so successful results concatenate
// to the original text. An invalid scheme leaves its accepted prefix.
bool URI_Parse(const char* text,std::string& scheme,std::string& authority,
               std::string& path,std::string& query,std::string& fragment);   // 0x4baa40

} // namespace Moho
