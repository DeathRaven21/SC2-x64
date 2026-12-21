#include "STISound.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
namespace {
// The original limit is measured in 60-byte records, irrespective of the
// size of a native string or the width of size_t.
constexpr std::size_t MaxRequests=0xffffffffu/0x3c;                              // 0x621b20, 0x621b30
void CheckLength(std::size_t n) {
    if (n>MaxRequests) throw std::length_error("vector<T> too long");             // 0x621aa0
}
} // namespace

STISoundRequest::STISoundRequest(const char* name) : mName(name) {}

STISoundRequest::STISoundRequest(const STISoundRequest& other) {
    *this=other;
}

STISoundRequest& STISoundRequest::operator=(const STISoundRequest& other) {
    mName=other.mName;
    mKind=other.mKind;
    const auto& p=other.mPosition;
    mPosition={gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
    mUnknown2C=gpg::LoadX87(other.mUnknown2C);
    mArmy=other.mArmy;
    mHero=other.mHero;
    mFlag35=other.mFlag35;
    mEntity=other.mEntity;
    return *this;
}

void ReserveSoundRequests(STISoundRequests& requests,std::size_t count) {
    CheckLength(count);
    requests.reserve(count);
}

STISoundRequests::iterator InsertSoundRequest(STISoundRequests& requests,std::size_t index,
                                              const STISoundRequest& value) {
    // 0x780d60. The source can be a request already in this vector.
    const auto n=requests.size();
    if (index>n) throw std::out_of_range("sound request index");
    CheckLength(n+1);
    const auto capacity=requests.capacity();
    auto pos=requests.begin()+index;
    if (n<capacity) {
        STISoundRequest copy(value);
        return requests.insert(pos,copy);
    }
    const auto growth=capacity/2;
    const auto target=capacity>MaxRequests-growth ? n+1 : std::max(n+1,capacity+growth);
    STISoundRequests next;
    next.reserve(target);
    next.insert(next.end(),requests.begin(),pos);
    next.push_back(value);
    next.insert(next.end(),pos,requests.end());
    requests.swap(next);
    return requests.begin()+index;
}

void AppendSoundRequest(STISoundRequests& requests,const STISoundRequest& value) {
    if (requests.size()<requests.capacity()) requests.push_back(value);
    else InsertSoundRequest(requests,requests.size(),value);
}
} // namespace Moho
