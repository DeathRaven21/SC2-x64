#include "CustomAIOptions.h"
#include "SimVectorCount.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <utility>

namespace Moho::UICustomAI {
namespace {
void Append(std::vector<std::string>& list,std::string value) {
    if (list.size()==list.capacity()) list.reserve(SimVectorAppendCapacity<28>(list.size()));
    list.push_back(std::move(value));
}
int Find(const std::vector<std::string>& list,const std::string& item) {        // 0xc44700
    auto it=std::find(list.begin(),list.end(),item);
    return it==list.end()?-1:int(it-list.begin());
}
} // namespace

// Only the three scalar fields pass through x87 loads on copy. The
// difficulty map copies its payloads as full words.
OptionRanges::OptionRanges(const OptionRanges& other)
    : minimum(gpg::LoadX87(other.minimum)),maximum(gpg::LoadX87(other.maximum)),
      value(gpg::LoadX87(other.value)),defaults(other.defaults) {}

void OptionRanges::Set(float number) {
    if (number<=maximum && number>=minimum) value=number;
}

float OptionRanges::Default(ECustomAIDiff level) const {
    auto it=defaults.find(level);
    return it==defaults.end()?0.f:it->second;
}

void OptionSelection::AddName(std::string name) { Append(names,std::move(name)); }
void OptionSelection::AddValue(std::string item) { Append(values,std::move(item)); }

int OptionSelection::FindValue(const std::string& value) const { return Find(values,value); }

void OptionSelection::Select(const std::string& name) {
    if (Find(names,name)>=0) selected=name;
}

int OptionSelection::SelectedIndex() const { return Find(names,selected); }

int OptionSelection::Default(ECustomAIDiff level) const {
    auto it=defaults.find(level);
    return it==defaults.end()?-1:it->second;
}
} // namespace Moho::UICustomAI