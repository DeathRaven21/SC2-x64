#include "UILabelLines.h"
#include "LanguageSettings.h"
#include "Localization.h"
#include "gpg/Str.h"
#include <algorithm>
#include <climits>
#include <cstring>

namespace Moho::ui {
namespace {
constexpr const char* breakMark="\xe2\x80\x8b";
int Truncate(float n) { return n>=-0x1p31f && n<0x1p31f?int(n):INT_MIN; }
bool LineBreak(char c) { return c=='\n' || c=='\r'; }
} // namespace

std::vector<std::string> LabelLines::Words(std::string text) {
    std::vector<std::string> result;
    std::size_t start=0;
    for (;;) {
        auto pos=std::string::npos;
        if (LanguageSettings::Get().whitespaceWrap) {
            // find_first_of uses individual bytes here, even for the
            // three bytes of the zero-width word separator.
            pos=text.find_first_of(" -\t\n\r\xe2\x80\x8b",start);
        } else {
            // Remove only the first explicit mark found on this pass.
            // The following newline search sees the shortened string.
            auto marker=text.find(breakMark,start);
            if (marker!=std::string::npos) text.erase(marker,3);
            pos=std::min(marker,std::min(text.find('\n',start),text.find("\r\n",start)));
            if (marker==start && pos==start) continue;
        }
        if (pos==std::string::npos) {
            result.push_back(text.substr(start));
            return result;
        }
        auto prefix=text.substr(start,pos-start);
        char ch=text[pos];
        if (gpg::kWordSeparators.find(ch)!=std::string::npos) {
            if (!prefix.empty()) result.push_back(std::move(prefix));
            result.emplace_back(1,ch);
            ++pos;
        } else result.push_back(std::move(prefix));
        if (start==pos) {
            result.emplace_back(1,ch);
            ++pos;
        }
        start=pos;
    }
}

void LabelLines::Layout(int width,bool wrap,const Measure& measure) {
    lines.clear();
    std::string current;
    auto push=[&] { lines.push_back(current);current.clear(); };
    int advance=0;
    for (auto word:Words(text)) {
        int size=Truncate(measure(word.c_str()));
        if (wrap && int(unsigned(size)+unsigned(advance))>width) {
            if (advance>0) push();
            if (size>width) {
                // Test each candidate against the unrounded font advance.
                // The first candidate has zero characters.
                const auto* source=word.c_str();
                int n=gpg::STR_Utf8Len(source);
                std::string part;
                for (int from=0,end=0;end<=n;++end) {
                    auto candidate=gpg::STR_Utf8SubString(source,from,end-from);
                    if (measure(candidate.c_str())>float(width)) {
                        // A single glyph wider than the box must still
                        // advance, even if there is no fitting prefix.
                        if (end<=from+1) {
                            part=std::move(candidate);
                            continue;
                        }
                        lines.push_back(part);
                        from=--end;
                        part.clear();
                    } else part=std::move(candidate);
                }
                word=std::move(part);
            }
            if (!word.empty() && gpg::kWordSeparators.find(word[0])!=std::string::npos) {
                if (LineBreak(word[0])) lines.emplace_back();
                word.erase(0,1);
            }
        } else if (!word.empty() && LineBreak(word[0])) {
            push();
            word.erase(0,1);
        }
        current+=word;
        advance=Truncate(measure(current.c_str()));
    }
    push();
}

void LabelLines::SetText(const std::string& source,lua_State* state,bool truncate,
                         int width,bool wrap,const Measure& measure) {
    text=state?LOC(state,source.c_str()):source;
    // Even after localization the initial measurement uses the argument.
    int size=Truncate(measure(source.c_str()));
    if (truncate && source.size()>=4) {
        std::string prefix;
        for (int count=1;count<int(text.size());++count) {
            if (measure(prefix.c_str())>float(width)) {
                text=std::move(prefix);
                break;
            }
            prefix=gpg::STR_Utf8SubString(text.c_str(),0,count);
        }
        if (size>width)
            text=gpg::STR_Utf8SubString(text.c_str(),0,int(text.size())-3)+"...";
    }
    Layout(width,wrap,measure);
    if (scrolling) elapsed=0;
}
} // namespace Moho::ui