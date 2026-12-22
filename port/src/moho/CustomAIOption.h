#pragma once
#include "CustomAIOptions.h"
#include "../gpg/FloatMath.h"
#include <type_traits>
#include <utility>

namespace Moho::UICustomAI {
struct OptionControls;
struct AIOptionBase {
    virtual void SetType(ECustomAIType value) { type=value; }                   // 0xc32400
    virtual void SetPreset(bool enabled) { preset=enabled; }                     // 0xc32410
    virtual ~AIOptionBase()=default;
    bool preset=false;
    ECustomAIType type=ECAIT_Range;
    std::string reloadRequest,changed;
};

template<class T>
struct AIOption : AIOptionBase {
    T value{};
    std::string name,key;
    unsigned auxiliary=0;                                                       // Word before controls
    OptionControls* controls=nullptr;                                           // Borrowed
    std::map<ECustomAIDiff,T> defaults;

    AIOption()=default;
    AIOption(const AIOption& other)
        : AIOptionBase(other),value(Copy(other.value)),name(other.name),key(other.key),
          auxiliary(other.auxiliary),controls(other.controls),defaults(other.defaults) {}
    AIOption& operator=(const AIOption&)=default;
    void Set(T next) { value=std::move(next); }                                 // 0xc3ca60 for strings
private:
    static T Copy(const T& source) {
        if constexpr (std::is_same_v<T,float>) return gpg::LoadX87(source);
        else return source;
    }
};

// The float and string edit controls each maintain an independent set of
// preset values. Range and selection controls store theirs inside value.
struct EditDefaults {
    std::map<ECustomAIDiff,float> numbers;
    std::map<ECustomAIDiff,std::string> strings;
};
} // namespace Moho::UICustomAI