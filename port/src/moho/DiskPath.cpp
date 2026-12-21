#include "DiskPath.h"
#include <algorithm>
#include <cstring>

namespace Moho::disk {
namespace {
constexpr auto none = std::string::npos;
bool Network(const std::string& s) {
    return s.size() >= 2 && s[0]=='/' && s[1]=='/' && (s.size()==2 || s[2]!='/');
}
}

void Path::Append(const char* text) {                                          // 0x47b080, 0x47c9d0
    if (!std::strncmp(text,"//:",3)) text += 3;
    if (!mValue.empty() && *text && *text!='/' && *text!='\\' &&
        mValue.back()!='/' && mValue.back()!=':') mValue += '/';
    while (*text) {
        mValue += *text=='\\' ? '/' : *text;
        ++text;
    }
}

size_t Path::RootPosition() const {                                             // 0x47ca60
    const auto& s = mValue;
    if (s.size()>2 && s[1]==':' && s[2]=='/') return 2;
    if (Network(s)) return s.find('/',2);
    return !s.empty() && s.front()=='/' ? 0 : none;
}

std::string Path::Windows() const {                                             // 0x47b0f0
    const size_t root = RootPosition();
    bool collapse = root != none;
    std::string out;
    size_t i = 0;
    if (Network(mValue)) {
        out = "\\\\";
        i = 2;
    }
    for (; i<mValue.size(); ++i) {
        if (mValue[i]!='/') out += mValue[i];
        else if (!(collapse && !out.empty() && out.back()=='\\')) {
            out += '\\';
            if (i>root) collapse = false;
        }
    }
    return out;
}

size_t Path::FilenamePosition(size_t length) const {                            // 0x47cb40
    if (!length || (length==2 && mValue.compare(0,2,"//")==0)) return 0;
    if (mValue[length-1]=='/') return length-1;
    size_t pos = mValue.rfind('/',length-1);
    if (pos==none) pos = mValue.rfind(':',length-2);
    return pos==none || (pos==1 && mValue[0]=='/') ? 0 : pos+1;
}

bool Path::TrailingSeparator(size_t pos) const {                                // 0x47d6d0
    while (pos && mValue[pos-1]=='/') --pos;
    if (!pos || (pos==2 && mValue[1]==':')) return false;
    if (pos>2 && mValue[1]=='/' && mValue.find('/',2)==pos) return false;
    return true;
}

std::string Path::Filename() const {                                            // 0x47c6e0
    const size_t pos = FilenamePosition(mValue.size());
    if (pos && mValue[pos]=='/' && TrailingSeparator(pos)) return ".";
    return mValue.substr(pos);
}

Path Path::Parent() const {                                                     // 0x47b270
    const size_t root = RootPosition();
    size_t pos = FilenamePosition(mValue.size());
    const bool separator = !mValue.empty() && mValue[pos]=='/';
    while (pos && pos-1!=root && mValue[pos-1]=='/') --pos;
    if (pos==1 && root==0 && separator) return {};
    return Path(mValue.substr(0,pos).c_str());
}

std::string Path::First(size_t& pos) const {                                    // 0x47d760
    pos = 0;
    const auto& s = mValue;
    size_t end = 0;
    if (Network(s)) end = 2;
    else if (!s.empty() && s.front()=='/') {
        while (pos+1<s.size() && s[pos+1]=='/') ++pos;
        return "/";
    }
    while (end<s.size() && s[end]!=':' && s[end]!='/') ++end;
    if (end<s.size() && s[end]==':') ++end;
    return s.substr(0,end);
}

std::string Path::RootName() const {                                            // 0x47c5c0
    size_t pos;
    auto first = First(pos);
    if (Network(first) || (!first.empty() && first.back()==':')) return first;
    return {};
}

std::vector<std::string> Path::Parts() const {                                  // 0x47c900, 0x47dc20
    std::vector<std::string> parts;
    size_t pos;
    auto part = First(pos);
    while (pos<mValue.size()) {
        parts.push_back(part);
        pos += part.size();
        if (pos==mValue.size()) break;
        if (mValue[pos]=='/') {
            if ((part.size()>2 && Network(part)) || part.back()==':') {
                part = "/";
                continue;
            }
            while (pos<mValue.size() && mValue[pos]=='/') ++pos;
            if (pos==mValue.size()) {
                if (TrailingSeparator(pos-1)) parts.emplace_back(".");
                break;
            }
        }
        part = mValue.substr(pos, mValue.find('/',pos)-pos);
    }
    return parts;
}

Path Path::Normalized() const {                                                 // 0x47b420
    Path out;
    if (mValue.empty()) return out;
    auto parts = Parts();
    for (size_t i=0; i<parts.size(); ++i) {
        const auto& part = parts[i];
        if (part=="." && i && i+1!=parts.size()) continue;
        if (part==".." && !out.mValue.empty()) {
            auto last = out.Filename();
            // This build excludes any two-byte name containing a dot.
            if (last.size()>2 ||
                (last.size()==2 && last[0]!='.' && last[1]!='.' && last[1]!=':') ||
                (last.size()==1 && last!="." && last!="/")) {
                out.mValue.resize(out.FilenamePosition(out.mValue.size()));     // 0x47c5a0
                if (!out.mValue.empty() && out.mValue.back()=='/' &&
                    out.RootPosition()!=out.mValue.size()-1) out.mValue.pop_back();
                if (out.mValue.empty() && i+2==parts.size() && parts.back()==".")
                    out.Append(".");
                continue;
            }
        }
        out.Append(part.c_str());
    }
    if (out.mValue.empty()) out.Append(".");
    return out;
}

Path Complete(const Path& name, const Path& base) {                              // 0x47b9b0
    if (name.Generic().empty() || name.Complete()) return name;
    Path path = name.RootName().empty() && name.HasRootDirectory()
        ? Path(base.RootName().c_str()) : base;
    path.Append(name.Generic().c_str());
    return path;
}
} // namespace Moho::disk
