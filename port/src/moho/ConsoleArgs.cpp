#include "ConsoleArgs.h"

namespace Moho {

void ParseConsoleCommand(const char* input,ConsoleArgs& args,std::string& remainder) { // 0x420180
    args.clear();
    std::string text=input ? input : "";
    std::size_t start=std::string::npos;
    bool quoted=false;
    auto emit=[&](std::size_t i) {
        if (start!=std::string::npos) {
            args.emplace_back(text,start,i-start); // 0x424eb0
            start=std::string::npos;
        }
    };
    std::size_t i=0;
    for (;i<text.size();++i) {
        const char c=text[i];
        if (quoted) {
            if (c=='"') {
                emit(i);
                quoted=false;
            } else if (c=='\\' && (text[i+1]=='"' || text[i+1]=='\\')) {
                text.erase(i,1); // 0x423150, skip the escaped character
            }
            continue;
        }
        if (c=='#' || (c=='/' && text[i+1]=='/')) break;
        if (c==';') {
            remainder.assign(text,i+1,std::string::npos);
            break;
        }
        if (c==' ' || c=='\t') {
            emit(i);
        } else if (start==std::string::npos) {
            // Quotes are special only at the beginning of an argument.
            if (c=='"') {
                start=i+1;
                quoted=true;
            } else {
                start=i;
                if (c=='\\' && text[i+1]=='"') text.erase(i,1);
            }
        }
    }
    emit(i);
}

std::string QuoteConsoleArg(const std::string& arg) { // 0x420570
    std::string result="\"";
    for (char c:arg) {
        if (c=='"' || c=='\\') result+='\\';
        result+=c;
    }
    result+='"';
    return result;
}

std::string JoinConsoleArgs(const ConsoleArgs& args) { // 0x420640
    std::string result;
    for (const auto& arg:args) {
        if (!result.empty()) result+=' ';
        if (arg.empty() || arg.find("//")!=std::string::npos ||
            arg.find_first_of("#; \t\"")!=std::string::npos)
            result+=QuoteConsoleArg(arg);
        else result+=arg;
    }
    return result;
}

} // namespace Moho
