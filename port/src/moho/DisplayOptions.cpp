#include "DisplayOptions.h"
#include "CommandLine.h"
#include <algorithm>
#include <cstdlib>

namespace Moho {
namespace {
std::string Join(const std::string& prefix,const std::string* qualifier,
                 const std::string& name) {                                    // 0xc9c810
    return qualifier?prefix+*qualifier+name:prefix+name;
}

bool Positive(const DisplayOptions::Values& values) {
    return std::all_of(values.begin(),values.end(),[](const auto& text) {
        return std::atoi(text.c_str())>0;
    });
}
} // namespace

const DisplayAliases& DisplayAliases::Get() {
    static const DisplayAliases aliases;
    return aliases;
}

bool DisplayOptions::Find(const std::string* qualifiers,const std::string* names,
                          int count,Values& args) const {
    for (const auto& prefix:DisplayAliases::Get().prefix) {
        if (prefix.empty()) break;
        auto match=[&](const std::string* qualifier) {
            for (auto* name=names;!name->empty();++name) {
                auto key=Join(prefix,qualifier,*name);
                if (command.Find(key.c_str(),count,&args)) return true;
            }
            return false;
        };
        if (qualifiers) {
            for (auto* q=qualifiers;!q->empty();++q) if (match(q)) return true;
        } else if (match(nullptr)) return true;
    }
    return false;
}

bool DisplayOptions::Adapter(Values& values) const {
    return Find(nullptr,DisplayAliases::Get().adapter.data(),1,values);
}

bool DisplayOptions::Maximize() const {
    Values values;
    return Find(nullptr,DisplayAliases::Get().maximize.data(),0,values);
}

bool DisplayOptions::DualHead(Values& values) const {
    auto& names=DisplayAliases::Get();
    // The original retries with four only if the two-value lookup misses.
    // An invalid dimension in a matched pair does not trigger that retry.
    if (!Find(names.dual.data(),names.head.data(),2,values) &&
        !Find(names.dual.data(),names.head.data(),4,values)) return false;
    return Positive(values);
}

bool DisplayOptions::Fullscreen(Values& values) const {
    return Find(nullptr,DisplayAliases::Get().fullscreen.data(),2,values) && Positive(values);
}

bool DisplayOptions::Windowed(Values& values) const {
    return Find(nullptr,DisplayAliases::Get().windowed.data(),2,values) && Positive(values);
}

bool DisplayOptions::SafeMode() const {
    Values values;
    return Find(nullptr,DisplayAliases::Get().safe.data(),0,values);
}
} // namespace Moho
