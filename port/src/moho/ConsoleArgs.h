#pragma once
#include <string>
#include <vector>

namespace Moho {

using ConsoleArgs=std::vector<std::string>;

// Parse one command, replacing args. A semicolon sets remainder to the
// unparsed suffix. Without a semicolon, remainder is left untouched.
void ParseConsoleCommand(const char* input,ConsoleArgs& args,std::string& remainder);
std::string QuoteConsoleArg(const std::string&);
std::string JoinConsoleArgs(const ConsoleArgs&);

} // namespace Moho
