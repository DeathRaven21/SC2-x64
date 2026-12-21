#include "Uri.h"

namespace Moho {

bool URI_Parse(const char* text,std::string& scheme,std::string& authority,
               std::string& path,std::string& query,std::string& fragment) {
    scheme.clear();
    authority.clear();
    path.clear();
    query.clear();
    fragment.clear();

    auto alpha=[](char c) { return (c>='a' && c<='z') || (c>='A' && c<='Z'); };
    if (!alpha(*text)) return false;
    scheme+=*text++;
    while (*text!=':') {
        const char c=*text++;
        if (!alpha(c) && !(c>='0' && c<='9') && c!='+' && c!='-' && c!='.') return false;
        scheme+=c;
    }
    scheme+=*text++;

    if (text[0]=='/' && text[1]=='/') {
        authority="//";
        text+=2;
        while (*text && *text!='/' && *text!='?' && *text!='#') authority+=*text++;
    }
    while (*text && *text!='?' && *text!='#') path+=*text++;
    while (*text && *text!='#') query+=*text++;
    fragment=text;
    return true;
}

} // namespace Moho
